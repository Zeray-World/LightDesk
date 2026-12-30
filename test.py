from pathlib import Path
import zipfile, pefile
from playwright.sync_api import sync_playwright

build=Path('build').resolve()
pagefile=build/'LightDesk.html'
assert pagefile.read_bytes()==(build/'LightDesk.txt').read_bytes()
with sync_playwright() as p:
    browser=p.chromium.launch(executable_path='/usr/bin/chromium',headless=True)
    c=browser.new_context(accept_downloads=True,viewport=dict(width=1320,height=810),offline=True,permissions=['clipboard-read','clipboard-write'])
    page=c.new_page()
    errors=[]
    page.on('pageerror',lambda error:errors.append(str(error)))
    page.on('console',lambda msg:print(msg.type,msg.text[:140]) if msg.type=='error' else None)
    page.route('https://local.test/*',lambda r:r.fulfill(body=(build/r.request.url.split('/')[-1]).read_bytes(),content_type='text/html'))
    page.goto('https://local.test/LightDesk.html')
    page.screenshot(path=str(build/'home.png'))
    def check_source(label):
        with page.expect_download(timeout=5000) as download:
            page.get_by_role('link',name='下载完整源码').click()
        assert download.value.suggested_filename=='LightDesk-v2-source.zip'
        target=build/(label+'-source.zip')
        download.value.save_as(target)
        assert target.read_bytes()==(build/'LightDesk-v2-source.zip').read_bytes()
        with zipfile.ZipFile(target) as z:
            assert z.testzip() is None
            assert {'LightDesk/'+n for n in ['maker.js','template.html','window.cpp','compile.sh','pack.py','test.py','README.md','LICENSE']} <= set(z.namelist())
            for name in z.namelist():
                assert z.read(name)==Path(name.removeprefix('LightDesk/')).read_bytes()
            print(label,'downloaded source files:',len(z.namelist()))
    check_source('original')
    page.click('#help')
    assert page.locator('dialog').is_visible()
    page.click('#close')
    for url,name in [('javascript:alert(1)','abc'),('data:text/abc','test'),('https://abc:xyz@example.com','abc'),('a.com','COM2'),('a.com','../escape'),('file:///etc/passwd',''),('a.com','abc:xx')]:
        page.fill('#url',url)
        page.fill('#name',name)
        page.click('button[type=submit]')
        assert page.locator('#message.error').is_visible(),(url,name)
    page.fill('#url','example.com/中文?q=%20&x=y#ok')
    page.fill('#name','书房')
    page.click('[aria-label="青色"]')
    page.screenshot(path=str(build/'demo.png'))
    page.click('#copy')
    source=page.evaluate("navigator.clipboard.readText()")
    assert source.startswith('<!doctype html>')
    assert '书房' not in source
    (build/'copied.html').write_text(source)
    def download(base,mode="system"):
        with page.expect_download(timeout=4000) as info:
            page.click('button[type=submit]')
        assert info.value.suggested_filename==base+'.zip'
        file=build/(mode+"-"+info.value.suggested_filename)
        info.value.save_as(file)
        with zipfile.ZipFile(file) as z:
            assert z.testzip() is None
            print(z.namelist(),file.stat().st_size)
            ini=z.read(base+'/App/window.ini').decode('utf-16')
            if mode=='browser':
                assert 'engine=browser' in ini and 'frame=system' in ini
                assert len(z.namelist())==3
            else:
                assert 'engine=webview2' in ini
                assert 'frame='+('custom' if mode in ['height','title'] else mode) in ini
                assert z.read(base+'/App/WebView2Loader.dll')==(build/'sdk/build/native/x64/WebView2Loader.dll').read_bytes()
            if mode in ['hidden','system','browser']:
                assert 'caption=' not in ini and 'height=' not in ini and 'color=' not in ini
            if mode=='custom':
                assert 'height=48' in ini and 'caption="我的阅读空间"' in ini and 'color=11564d' in ini
            if mode=='height':
                assert 'height=30' in ini and 'caption=""' in ini
            if mode=='title':
                assert 'height=36' in ini and 'caption="自定义"' in ini
            raw=z.read(base+'/'+base+'.exe')
            pe=pefile.PE(data=raw)
            assert pe.FILE_HEADER.Machine==0x8664 and pe.OPTIONAL_HEADER.Subsystem==2
            for res in pe.DIRECTORY_ENTRY_RESOURCE.entries:
                if res.id==3:
                    assert len(res.directory.entries)==6
                    for r in res.directory.entries:
                        data=r.directory.entries[0].data.struct
                        loc=pe.get_offset_from_rva(data.OffsetToData)
                        assert len(set(raw[loc+40:loc+data.Size]))>10
                        if mode!='system' and raw[loc+4]==128:
                            assert raw[loc+40+4*1000:loc+40+4*1000+4]==bytes([120,136,0,255])
                            assert raw[loc+43]==0
            z.extractall(build/'test')
            url=z.read(base+'/App/site.txt').decode().strip()
            print(url)
            return url
    assert download('书房')=='https://example.com/%E4%B8%AD%E6%96%87?q=%20&x=y#ok'
    # The fixture is created in the browser. Check that its center pixels make it into the PE.
    import base64
    png=page.evaluate("""() => {
        const canvas=document.createElement('canvas');
        canvas.width=canvas.height=128;
        const g=canvas.getContext('2d');
        g.fillStyle='#008878';g.beginPath();g.roundRect(0,0,128,128,29);g.fill();
        g.fillStyle='#fff';
        g.fill(new Path2D('M16 32 Q36 25 60 38 V101 Q36 88 16 95 Z M112 32 Q92 25 68 38 V101 Q92 88 112 95 Z'));
        g.fillStyle='#91e6ce';
        g.fill(new Path2D('M25 45 Q38 43 51 49 V55 Q38 50 25 51 Z M25 61 Q38 59 51 65 V71 Q38 66 25 67 Z'));
        return canvas.toDataURL().split(',')[1];
    }""")
    page.fill('#url','https://example.com')
    page.fill('#name','书房')
    page.set_input_files('#file',dict(name='我的书房.png',mimeType='image/png',buffer=base64.b64decode(png)))
    page.wait_for_selector('#fileInfo:not([hidden])')
    page.check('#styleBar')
    page.fill('#text','我的阅读空间')
    page.locator('#color').evaluate("e=>{e.value='#11564d'; e.dispatchEvent(new Event('input',{bubbles:true}))}")
    page.check('#sizeBar')
    for h in [24,36,72,48]:
        page.fill('#height',str(h))
        assert page.locator('.bar').bounding_box()['height']==h
        assert page.inner_text('#pixels')==str(h)+' px'
    assert page.locator('#caption').inner_text()=='我的阅读空间'
    assert page.locator('.bar').evaluate("e=>getComputedStyle(e).backgroundColor")=='rgb(17, 86, 77)'
    page.get_by_text("复制 HTML", exact=True).wait_for()
    page.screenshot(path=str(build/'custom.png'),full_page=True)
    assert download('书房','custom')=='https://example.com/'
    page.check('#hide')
    assert not page.is_checked('#styleBar') and not page.is_checked('#sizeBar')
    assert page.locator('.bar').is_hidden()
    assert page.is_disabled('#styleBar') and page.is_disabled('#sizeBar')
    download('书房','hidden')
    page.screenshot(path=str(build/'seam.png'),full_page=True)
    page.locator('label:has(#browser)').click()
    assert page.locator('#options').is_hidden() and page.locator('.bar').is_visible()
    assert page.locator('#browserHint').is_visible()
    download('书房','browser')
    page.screenshot(path=str(build/'browser.png'),full_page=True)
    page.locator('label:has(#webview)').click()
    page.click('#reset')
    assert not page.is_checked('#hide') and page.is_disabled('#height')
    assert page.locator('.bar').bounding_box()['height']==36
    page.check('#sizeBar')
    page.fill('#height','30')
    download('书房','height')
    page.uncheck('#sizeBar')
    page.check('#styleBar')
    assert page.locator('.bar').bounding_box()['height']==36
    page.fill('#text','自定义')
    download('书房','title')
    page.click('#clear')
    assert page.locator('#palette').is_visible()
    page.set_input_files('#file',dict(name='x.png',mimeType='image/png',buffer=b'not an image'))
    page.wait_for_selector('#message.error')
    page.click('#reset')
    page.goto('https://local.test/copied.html')
    check_source('copied')
    page.fill('#url','https://example.com')
    assert download('example.com')=='https://example.com/'
    page.fill('#url','http://localhost:4500/test')
    page.fill('#name','笔记')
    assert download('笔记')=='http://localhost:4500/test'
    for w in [390,320,850,851,960,1150]:
        page.set_viewport_size(dict(width=w,height=845))
        if w in [390,851]:
            page.screenshot(path=str(build/f'small{w}.png'),full_page=True)
        assert page.evaluate("document.body.scrollWidth<=window.innerWidth"),w
    browser.close()
    print('errors',errors)
    assert not errors
