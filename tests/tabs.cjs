const fs=require('node:fs'),assert=require('node:assert/strict'),{chromium}=require(process.env.PLAYWRIGHT_MODULE || 'playwright');
const html=fs.readFileSync(require('node:path').join(__dirname,'../OpenAIRMX/Page.h'),'utf8').split('R"HTML(')[1].split(')HTML";')[0];
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROME_PATH,headless:true});
 try{
 const page=await browser.newPage({viewport:{width:414,height:828},isMobile:true,hasTouch:true,deviceScaleFactor:2,locale:'zh-CN',colorScheme:'dark',timezoneId:'Asia/Shanghai'});
 const errors=[];
 page.setDefaultTimeout(4000);
 page.on('pageerror',e=>errors.push(e.message));
 const units=Array.from({length:6},(_,n)=>({unit:n+1,model:n<3?'AirWater A3S':'AirPro',name:'',online:n!=4}));
 let devices=units.slice(0,4),reject=false;
 await page.route('**/*',route=>{
   const req=route.request(),url=new URL(req.url()),path=url.pathname,unit=Number(url.searchParams.get('unit')||'1'),d=devices.find(d=>d.unit===unit);
   if(path==='/') return route.fulfill({contentType:'text/html; charset=utf-8',body:html});
   if(path==='/api/state')return route.fulfill({json:{...d,devices,version:'0.5.3',clock:true,paired:true,power:true,mode:1,canControl:d.online,
      canSetTarget:true,temperature:22.6,humidity:46,target:50,water:60,fan:40,waterType:1,rpm:720,heat:0,denoise:1,g4:60,carbon:48,hepa:90,co2:680,pm25:12,countdown:null}});
   if(path==='/api/weekly')return route.fulfill({json:[{minute:420,days:31,on:true,enabled:true,mode:1,target:50},{minute:1350,days:127,on:false,enabled:true}]});
   if(path==='/api/layout'){
     if(reject)return route.fulfill({status:500,body:'保存失败，请重试'});
     const layout=JSON.parse(req.postData());
     devices=layout.map(item=>({...devices.find(d=>d.unit===item.unit),...item}));
     return route.fulfill({json:{}});
   }
   return route.abort();
 });
 async function open(suffix=''){
   await page.goto('http://controller.test/'+suffix);
   await page.locator('#oa-list .oa-rule').first().waitFor({state:'attached'});
 }
 await open();
 assert.deepEqual(await page.locator('#oa-devices a').allTextContents(),['加湿器 1','加湿器 2','加湿器 3','新风机 1']);
 await page.tap('#oa-manage');
 await page.locator('#oa-manager').waitFor();
 assert.equal(new URL(page.url()).hash,'#devices');
 assert.equal(await page.locator('#oa-dashboard').isVisible(),false);
 await page.fill('[data-unit="2"] input','卧室');
 await page.tap('[data-unit="2"] [data-up]');
 reject=true;
 await page.tap('#oa-layout-save');
 await page.locator('#oa-layout-error').waitFor();
 assert.equal(await page.inputValue('[data-unit="2"] input'),'卧室');
 reject=false;
 await page.tap('#oa-layout-save');
 await page.locator('#oa-devices a').first().waitFor();
 await page.waitForFunction(()=>document.querySelector('#oa-devices a').textContent==='卧室');
 assert.deepEqual(await page.locator('#oa-devices a').allTextContents(),['卧室','加湿器 1','加湿器 3','新风机 1']);
 devices=units.slice(0,4);
 await page.reload();
 await page.locator('#oa-devices a').first().waitFor();
 for(const w of [320,360,375,390,414,428]){
   await page.setViewportSize({width:w,height:828});
   const measures=await page.evaluate(()=>{
     const list=document.querySelector('#oa-devices'),tabs=[...list.children];
     return [list.clientWidth,list.scrollWidth,tabs.map(t=>getComputedStyle(t).color),tabs.every(t=>t.offsetTop===tabs[0].offsetTop)];
   });
   assert(measures[0]>0,'Tab strip missing at '+w+'px');
   assert(measures[3]);assert.equal(measures[2][0],'rgb(255, 255, 255)');
   assert(measures[2].slice(1).every(color=>color==='rgba(255, 255, 255, 0.5)'));
 }
 await page.setViewportSize({width:375,height:812});
 devices=units.slice();
 await open('?unit=6');
 const visible=await page.evaluate(()=>{
   const q=s=>document.querySelector(s).getBoundingClientRect(),tab=q('#oa-devices [aria-current]'),nav=q('#oa-devices'),button=q('#oa-manage');
   return tab.left>=nav.left-1 && tab.right<=nav.right+1 && button.right<=innerWidth && button.left>=nav.right && innerWidth>=document.documentElement.scrollWidth;
 });
 assert(visible);
 await page.tap('#oa-manage');
 await page.tap('#oa-return');
 await page.locator('#oa-strip').waitFor();
 devices=units.slice(0,1);
 await open();
 assert.equal(await page.locator('#oa-strip').isVisible(),false);
 assert.equal(await page.locator('#oa-devices a').count(),0);
 await page.getByText('设备设置',{exact:true}).click();
 await page.tap('#oa-single-manage');
 assert.equal(await page.locator('.oa-move').first().isVisible(),false);
 await page.fill('[data-unit="1"] input','主卧加湿器');
 await page.tap('#oa-layout-save');
 await page.waitForFunction(()=>document.querySelector('#oa-model').textContent==='主卧加湿器');
 assert.equal(await page.locator('#oa-strip').isVisible(),false);
 devices.push(units[1]);
 await page.locator('#oa-strip').waitFor();
 assert.deepEqual(await page.locator('#oa-devices a').allTextContents(),['主卧加湿器','加湿器 2']);
 await open('?unit=2#devices');
 await page.locator('#oa-manager').waitFor();
 await page.tap('#oa-return');
 await page.locator('#oa-strip').waitFor();
 assert.deepEqual(errors,[]);
 console.log('PASS single & hot registration, 4 text tabs, 6-device overflow, taps, failed save, direct link');
 }finally{await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1});
