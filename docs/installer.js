const $ = id => document.getElementById(id);
const flash=$('flash'),save=$('save'),secret=$('secret'),agree=$('agree'),progress=$('progress');
const supported=!!navigator.serial && window.isSecureContext;
const pause=ms=>new Promise(resolve=>setTimeout(resolve,ms));
let busy=false;
class Notice extends Error {}
function status(text,error=false){
  $('message').textContent=text;
  $('message').classList.toggle('error',error);
}
function controls(){
  flash.disabled=busy||!supported||!agree.checked;
  save.disabled=busy||!supported||!secret.value.trim();
  secret.disabled=agree.disabled=busy||!supported;
}
async function image(){
  const response=await fetch('./QweAI.bin',{cache:'no-store',credentials:'omit'});
  if(!response.ok)throw new Notice('Не удалось скачать прошивку. Проверьте подключение к интернету.');
  const bytes=new Uint8Array(await response.arrayBuffer());
  const digest=new Uint8Array(await crypto.subtle.digest('SHA-256',bytes));
  const hex=Array.from(digest,x=>x.toString(16).padStart(2,'0')).join('');
  if(hex!=='243e746f249680246f31c463d18d257111fc867254bf66726a1077fa595a5a87')
    throw new Notice('Контрольная сумма прошивки не совпала. Обновите страницу. Запись отменена.');
  return bytes;
}
async function install(port){
  status('Проверяю образ QweAI 1.4…');
  const bytes=await image();
  const {Transport,ESPLoader}=await import('./esp.js');
  const transport=new Transport(port);
  const loader=new ESPLoader({transport,baudrate:460800,terminal:{clean(){},write(){},writeLine(){}}});
  let connected=false;
  try{
    status('Подключаюсь к загрузчику ESP32…');
    const chip=await loader.main();
    connected=true;
    if(!chip.startsWith('ESP32-PICO-V3-02')||loader.secureDownloadMode)
      throw new Notice('Не найден ожидаемый чип M5StickC Plus2. Запись отменена.');
    // Keep the NVS sector (0x9000–0xdfff) and the LittleFS partition intact.
    const fileArray=[[0x1000,0x8000],[0x8000,0x9000],[0xe000,0x10000],[0x10000,bytes.length]]
      .map(([address,end])=>({address,data:bytes.slice(address,end)}));
    const total=fileArray.reduce((n,f)=>n+f.data.length,0);
    progress.hidden=false;
    await loader.writeFlash({fileArray,flashMode:'keep',flashSize:'keep',flashFreq:'keep',eraseAll:false,compress:true,
      reportProgress(i,written,size){
        const prev=fileArray.slice(0,i).reduce((n,f)=>n+f.data.length,0);
        const percent=Math.min(99,Math.floor(100*(prev+fileArray[i].data.length*written/size)/total));
        progress.value=percent;
        status('Запись и проверка · '+percent+'% — не отключайте USB.');
      }});
    await loader.after('hard_reset');
    connected=false;
    progress.value=100;
    status('QweAI 1.4 записана. Дождитесь главного экрана и перейдите к настройке ключа.');
  }finally{
    if(connected)await loader.after('hard_reset').catch(()=>{});
    await transport.disconnect().catch(()=>{});
  }
}
async function expect(port,pattern,fail){
  const reader=port.readable.getReader();
  const timer=setTimeout(()=>reader.cancel().catch(()=>{}),12000);
  const decoder=new TextDecoder();
  let buffer='';
  try{
    while(true){
      const {value,done}=await reader.read();
      if(done)throw new Notice(fail);
      buffer=(buffer+decoder.decode(value,{stream:true})).slice(-4096);
      if(buffer.includes('QWE_ERROR'))throw new Notice('Стик отклонил ключ. Проверьте его и повторите запись.');
      if(pattern.test(buffer))return;
    }
  }finally{clearTimeout(timer);reader.releaseLock()}
}
async function configure(port){
  const value=secret.value.trim();
  if(!/^[!-~]{16,512}$/.test(value))throw new Notice('Вставьте полный API-ключ без пробелов и префикса Bearer.');
  await port.open({baudRate:115200});
  try{
    status('Перезапускаю стик и проверяю наличие QweAI…');
    await port.setSignals({dataTerminalReady:false,requestToSend:true});
    await pause(120);
    await port.setSignals({dataTerminalReady:false,requestToSend:false});
    await expect(port,/QweAI ready display=240x135/,'QweAI не ответила. Ключ не отправлен. Проверьте порт и версию прошивки.');
    const writer=port.writable.getWriter();
    try{
      const payload=new TextEncoder().encode(JSON.stringify({qwe:1,giga:value})+'\n');
      await writer.write(payload);
    }finally{writer.releaseLock()}
    await expect(port,/QWE_SAVED/,'Нет подтверждения записи. Проверьте стик и повторите настройку.');
    await pause(350);
    status('Стик подтвердил сохранение ключа. Подключите Wi-Fi и откройте «Проверка связи» в меню B.');
  }finally{await port.close().catch(()=>{})}
}
async function run(action){
  if(busy||!supported)return;
  busy=true;
  controls();
  progress.value=0;
  progress.hidden=true;
  status('Выберите порт стика в окне браузера.');
  try{
    const port=await navigator.serial.requestPort({filters:[{usbVendorId:0x1a86,usbProductId:0x55d4}]});
    await action(port);
  }catch(e){
    progress.hidden=true;
    status(e.name==='NotFoundError'?'Порт не выбран.':e instanceof Notice?e.message:
      'Не удалось завершить операцию. Проверьте USB, закройте монитор порта и повторите попытку.',true);
  }finally{
    if(action===configure)secret.value='';
    agree.checked=false;
    busy=false;
    controls();
  }
}
$('support').hidden=supported;
for(const h of [6,8,14,9,20,34,52,30,61,83,56,35,48,20,40,67,92,62,34,54,75,38,21,29,44,30,16,10,7]){
  const bar=document.createElement('i');
  bar.style.height=h+'%';
  $('wave').append(bar);
}
flash.onclick=()=>run(install);
save.onclick=()=>run(configure);
agree.onchange=secret.oninput=controls;
window.addEventListener('beforeunload',event=>{if(busy){event.preventDefault();event.returnValue=true}});
window.addEventListener('pagehide',()=>{secret.value='';agree.checked=false;controls()});
controls();
