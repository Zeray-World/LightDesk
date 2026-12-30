'use strict';
const $ = id => document.getElementById(id);
const payload = JSON.parse($('payload').textContent);
const utf8 = new TextEncoder();
const bytes = text => Uint8Array.from(atob(text), c=>c.charCodeAt(0));
const colors = {
  '蓝色':'#2962e8','紫色':'#7c50dc','青色':'#008878','橙色':'#e76b29','玫红':'#d74271','深灰':'#354358'
};
let ink = colors['蓝色'];
let original;
document.addEventListener('DOMContentLoaded', () => {
  // Keep a clean copy. Never copy a visitor's address or app name into shared HTML.
  original = '<!doctype html>\n'+document.documentElement.outerHTML;
  for (const [name, value] of Object.entries(colors)) {
    const b = document.createElement('button');
    b.type = 'button';
    b.className = 'swatch';
    b.title = name;
    b.setAttribute('aria-label',name);
    b.setAttribute('aria-pressed',String(ink === value));
    b.style.setProperty('--color',value);
    b.innerHTML = '<svg viewBox="0 0 24 24"><path d="M5 12l5 5 9-10" stroke-width="2.6"/></svg>';
    b.onclick = () => {
      for (const node of $('palette').children) node.setAttribute('aria-pressed',String(node === b));
      ink = value;
      render();
    };
    $('palette').append(b);
  }
  render();
  $('maker').querySelector('button[type=submit]').disabled=false;
});
$('help').onclick = () => $('guide').showModal();
$('close').onclick = () => $('guide').close();
$('copy').onclick = async () => {
  let ok = false;
  try {await navigator.clipboard.writeText(original); ok = true}
  catch {
    const temp = document.createElement('textarea');
    temp.style.cssText='position:fixed;left:-5000px';
    temp.value = original;
    document.body.append(temp);
    temp.select();
    try {ok = document.execCommand('copy')} catch {}
    temp.remove();
  }
  if (!ok) save(new Blob([original],{type:'text/plain;charset=utf-8'}),'LightDesk.txt');
  $('copy').querySelector('span').textContent = ok ? '已复制 HTML' : '已导出 TXT';
  setTimeout(() => $('copy').querySelector('span').textContent = '复制 HTML',2500);
};
function getSite() {
  const input = $('url').value.trim();
  if (!input || /[\x00-\x1f\\]/.test(input)) return null;
  let url;
  try {
    if (/^[a-z][\w+.-]*:/i.test(input) && !/^https?:\/\//i.test(input) &&
        !/^[\w.-]+:\d+([/?#]|$)/.test(input)) return null;
    url = new URL(/^https?:\/\//i.test(input) ? input : 'https://'+input);
  } catch {return null}
  if (!['http:','https:'].includes(url.protocol) || !url.hostname || url.username || url.password ||
      url.href.length>8192 || url.hostname.length>255 || /[<>%"]/.test(url.hostname)) return null;
  return url;
}
function display(url) {
  let fallback = url ? url.hostname.replace(/^www\./i,'').replace(/:/g,'-').slice(0,48).replace(/\.+$/,'') : '我的应用';
  const name = $('name').value.trim() || fallback || '我的应用';
  const first = Array.from(name)[0].toUpperCase();
  const letter = /^[\p{L}\p{N}]$/u.test(first) ? first : 'L';
  const site = url ? (url.protocol==='http:' ? 'http://' : '') + url.hostname : 'example.com';
  return {name,letter,site};
}
let picture=null, pictureUrl='', reading=false, iconError=false;
const bar=document.querySelector('.bar');
const submit=$('maker').querySelector('[type=submit]');
$('pick').onclick=()=>$('file').click();
// Extract embedded PNG payload from an ICO container when the browser cannot decode the container directly.
function findIcoPng(buf) {
  const view=new DataView(buf);
  if(buf.byteLength<22 || view.getUint16(0,true)!==0 || view.getUint16(2,true)!==1) return null;
  const count=view.getUint16(4,true);
  let best=null, bestArea=0;
  for(let i=0;i<count;i++){
    const base=6+i*16;
    if(base+16>buf.byteLength) break;
    const w=view.getUint8(base)||256, h=view.getUint8(base+1)||256;
    const size=view.getUint32(base+8,true), off=view.getUint32(base+12,true);
    if(off+size>buf.byteLength || size<8) continue;
    const b=new Uint8Array(buf,off,size);
    if(b[0]===137 && b[1]===80 && b[2]===78 && b[3]===71){
      const area=w*h;
      if(area>=bestArea){bestArea=area; best=b;}
    }
  }
  return best ? new Blob([best],{type:'image/png'}) : null;
}
async function loadImageElement(blob, urls) {
  const img=new Image();
  const u=URL.createObjectURL(blob);
  urls.push(u);
  img.src=u;
  await img.decode();
  return img;
}
$('clear').onclick=()=>{
  picture=null;
  pictureUrl='';
  iconError=false;
  $('file').value='';
  render();
};
$('file').onchange=async()=>{
  const file=$('file').files[0];
  if (!file) return;
  const urls=[];
  let errMsg='';
  reading=true;
  iconError=false;
  $('pick').disabled=$('clear').disabled=submit.disabled=true;
  try {
    if (!/\.(png|jpe?g|jfif|ico|webp|bmp)$/i.test(file.name) || file.size>8*1024*1024)
      throw Error('请选择 8 MB 以内的 PNG、JPG、WebP、BMP 或 ICO 图片。');
    let img=null;
    try { img=await loadImageElement(file,urls); } catch { img=null; }
    if (!img && /\.ico$/i.test(file.name)) {
      const png=findIcoPng(await file.arrayBuffer());
      if (png) { try { img=await loadImageElement(png,urls); } catch { img=null; } }
    }
    if (!img) throw Error('图片读取失败，请换一张 PNG、JPG、WebP 或 ICO 图片。');
    const w=img.naturalWidth,h=img.naturalHeight;
    if (!w || !h || w>8192 || h>8192) throw Error('请选择宽高不超过 8192 像素的图片。');
    const c=document.createElement('canvas');
    c.width=c.height=256;
    const ctx=c.getContext('2d');
    ctx.imageSmoothingQuality='high';
    const s=256/Math.max(w,h);
    ctx.drawImage(img,(256-w*s)/2,(256-h*s)/2,w*s,h*s);
    picture=c;
    pictureUrl=c.toDataURL();
    iconError=false;
    $('filename').textContent=file.name;
  } catch(error) {
    picture=null;
    pictureUrl='';
    iconError=true;
    $('filename').textContent=file.name+'（未生效）';
    errMsg='图标未生效，已阻止生成：'+(error.name==='Error'?error.message:'图片读取失败')+'（请换一张图，或点“移除”使用默认首字图标）';
  } finally {
    for(const u of urls) URL.revokeObjectURL(u);
    $('file').value='';
    reading=false;
    $('pick').disabled=$('clear').disabled=false;
    render();
    if (errMsg) fail(errMsg,'pick');
  }
};
$('reset').onclick=()=>{
  for(const id of ['hide','styleBar','sizeBar']) $(id).checked=false;
  $('color').value='#275fe7';
  $('text').value='';
  $('height').value='36';
  iconError=false;
  render();
};
function settings() {
  const browser=$('browser').checked;
  const hide=!browser && $('hide').checked;
  const style=!browser && !hide && $('styleBar').checked;
  const size=!browser && !hide && $('sizeBar').checked;
  return {browser,hide,style,size,frame:hide?'hidden':style||size?'custom':'system',
          height:size?Number($('height').value):36,
          color:style?$('color').value:'#f3f6fa',
          caption:style?$('text').value.trim().replace(/[\x00-\x1f]/g,''):''};
}
function windowConfig(name) {
  const opt=settings();
  const lines=['[window]','engine='+(opt.browser?'browser':'webview2'),'frame='+opt.frame];
  if(opt.frame==='custom') {
    lines.push('height='+opt.height,'color='+opt.color.slice(1),
               'caption="'+(opt.style?opt.caption||name:'')+'"');
  }
  // A BOM tells the Windows profile API to read Unicode without relying on the system code page.
  const str='\ufeff'+lines.join('\r\n')+'\r\n';
  const data=new DataView(new ArrayBuffer(str.length*2));
  for(let i=0;i<str.length;i++) data.setUint16(i*2,str.charCodeAt(i),true);
  return new Uint8Array(data.buffer);
}
function render() {
  submit.disabled=reading||iconError;
  const {name,letter,site}=display(getSite());
  const opt=settings();
  $('message').hidden=true;
  $('title').textContent=name;
  $('domain').textContent=site;
  $('pick').querySelector('span').textContent=picture?'更换图标':'上传图标';
  $('palette').hidden=!!picture;
  $('fileInfo').hidden=!picture&&!iconError;
  $('engineHint').textContent=opt.browser?'使用默认浏览器的登录和缓存，可能以标签页打开。':'独立窗口和数据目录，首次使用需重新登录。';
  $('modeLabel').textContent=opt.browser?'跟随浏览器':opt.hide?'已隐藏':opt.frame==='system'?'系统默认':'自定义';
  $('browserHint').hidden=!opt.browser;
  $('options').hidden=$('reset').hidden=opt.browser;
  $('controls').hidden=opt.hide;
  $('seamHint').hidden=!opt.hide;
  $('hide').disabled=opt.browser;
  for(const id of ['styleBar','sizeBar']) $(id).disabled=opt.browser||opt.hide;
  $('styleFields').classList.toggle('dim',!opt.style);
  $('sizeFields').classList.toggle('dim',!opt.size);
  $('text').disabled=$('color').disabled=!opt.style;
  $('height').disabled=!opt.size;
  $('pixels').textContent=$('height').value+' px';
  bar.hidden=opt.hide;
  bar.style.height=opt.height+'px';
  const rgb=parseInt(opt.color.slice(1),16);
  bar.style.background=opt.color;
  bar.style.color=((rgb>>16)*299+((rgb>>8)&255)*587+(rgb&255)*114>=150000)?'#18202f':'white';
  $('caption').textContent=opt.browser?site:opt.style?opt.caption||name:name+'  —  '+site;
  document.documentElement.style.setProperty('--accent',ink);
  for (const el of document.querySelectorAll('.icon')) {
    const generic=opt.browser && !el.closest('.center');
    el.classList.toggle('image',!!picture&&!generic);
    el.style.backgroundColor=generic?'#75849a':'';
    if (generic) el.textContent='◎';
    else if (picture) {
      if(!el.firstChild || el.firstChild.src!==pictureUrl) {
        const img=new Image();
        img.src=pictureUrl;
        img.alt='';
        el.replaceChildren(img);
      }
    } else el.textContent=letter;
  }
}
$('maker').oninput=event=>{
  if(event.target===$('hide') && $('hide').checked)
    $('styleBar').checked=$('sizeBar').checked=false;
  render();
};
function fail(text,field) {
  $('message').textContent=text;
  $('message').className=field?'error':'';
  $('message').hidden=false;
  if (field) $(field).focus();
}
function save(blob,name) {
  const a = document.createElement('a');
  a.href=URL.createObjectURL(blob);
  a.download=name;
  document.body.append(a);
  a.click();
  a.remove();
  setTimeout(()=>URL.revokeObjectURL(a.href),60000);
}

// Replace the pixel arrays of the compiled Win32 icon resources, preserving PE layout.
function executable(letter) {
  const exe = bytes(payload.exe);
  if(crc32(exe)!==payload.exeCRC) throw Error();
  const canvas=document.createElement('canvas');
  for (const [start,n] of payload.icons) {
    canvas.width=canvas.height=n;
    const ctx=canvas.getContext('2d');
    if(picture){
      ctx.imageSmoothingQuality='high';
      ctx.drawImage(picture,0,0,n,n);
    } else {
      ctx.fillStyle=ink;
      ctx.beginPath();
      ctx.roundRect(0,0,n,n,n*.24);
      ctx.fill();
      ctx.fillStyle='white';
      ctx.font='bold '+Math.round(n*.59)+'px "Segoe UI","Microsoft YaHei",sans-serif';
      ctx.textAlign='center';
      const m=ctx.measureText(letter);
      ctx.fillText(letter,n/2,(n+m.actualBoundingBoxAscent-m.actualBoundingBoxDescent)/2,n*.84);
    }
    const pix=ctx.getImageData(0,0,n,n).data;
    const stride=4*Math.ceil(n/32);
    for(let y=0;y<n;y++) for(let x=0;x<n;x++){
      const i=4*((n-1-y)*n+x), k=start+4*(y*n+x);
      exe[k]=pix[i+2]; exe[k+1]=pix[i+1]; exe[k+2]=pix[i]; exe[k+3]=pix[i+3];
      if(!pix[i+3]) exe[start+4*n*n+y*stride+(x>>3)]|=128>>(x%8);
    }
  }
  return exe;
}
const crcTable = Uint32Array.from({length:256},(_,v)=>{
  for (let i=0;i<8;i++) v=(v>>>1)^((v&1)?0xedb88320:0);
  return v;
});
function crc32(data) {
  let c=0xffffffff;
  for(const b of data) c=(c>>>8)^crcTable[(c^b)&255];
  return (c^0xffffffff)>>>0;
}
// ZIP, stored entries with UTF-8 paths. No network dependencies.
function zip(files) {
  const contents=[], directory=[];
  const now=new Date();
  const time=(now.getHours()<<11)|(now.getMinutes()<<5)|(now.getSeconds()>>1);
  const day=((now.getFullYear()-1980)<<9)|((now.getMonth()+1)<<5)|now.getDate();
  const u16=v=>[v&255,(v>>>8)&255], u32=v=>[...u16(v),...u16(v>>>16)];
  let pos=0, size=0;
  for(const [path,data] of files) {
    const name=utf8.encode(path);
    const meta=[...u16(20),...u16(2048),0,0,...u16(time),...u16(day),...u32(crc32(data)),...u32(data.length),...u32(data.length),...u16(name.length),0,0];
    const local=new Uint8Array([80,75,3,4,...meta,...name]);
    const central=new Uint8Array([80,75,1,2,20,0,...meta,0,0,0,0,0,0,...u32(path.endsWith('/')?16:0),...u32(pos),...name]);
    contents.push(local,data);
    directory.push(central);
    pos+=local.length+data.length;
    size+=central.length;
  }
  const end=new Uint8Array([80,75,5,6,0,0,0,0,...u16(files.length),...u16(files.length),...u32(size),...u32(pos),0,0]);
  return new Blob([...contents,...directory,end],{type:'application/zip'});
}
$('maker').onsubmit=event=>{
  event.preventDefault();
  if(reading || iconError) { if(iconError) fail('图标未加载成功，请先换图或点“移除”。','pick'); return; }
  const url=getSite();
  if (!url) return fail('请输入有效的 HTTP 或 HTTPS 网址，不能包含账号或密码。','url');
  const {name,letter}=display(url);
  if (/[\x00-\x1f<>:"/\\|?*\u202a-\u202e\u2066-\u2069]/u.test(name) || /\p{Cf}/u.test(name) ||
      /^(con(in\$|out\$)?|prn|aux|nul|com[0-9¹²³]|lpt[0-9¹²³]) *(?:\.|$)/i.test(name) ||
      /^[.]|[.]$|\.(exe|lnk|cmd|bat)$/i.test(name) || name.length>48)
    return fail('请换一个可用作 Windows 文件名的名称，无需填写扩展名。','name');
  try {
    const base=name+'/';
    const files=[
      [base+name+'.exe',executable(letter)],
      [base+'App/site.txt',utf8.encode(url.href+'\r\n')],
      [base+'App/window.ini',windowConfig(name)]
    ];
    if (!settings().browser) files.push(
      [base+'App/WebView2Loader.dll',bytes(payload.dll)],
      [base+'App/Notices.txt',bytes(payload.license)],
      [base+'Data/',new Uint8Array()]
    );
    for (const [file,data] of files) if(file.endsWith('.dll') && crc32(data)!==payload.dllCRC) throw Error();
    save(zip(files),name+'.zip');
    fail('已生成 '+name+'.zip，完整解压后双击 '+name+'.exe。');
  } catch {fail('生成失败。请检查 HTML 是否复制完整，并使用新版 Edge 或 Chrome。','url')}
};
