const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {chromium} = require(process.env.PLAYWRIGHT_MODULE || 'playwright');
const html = fs.readFileSync(path.join(__dirname,'../OpenAIRMX/Page.h'),'utf8').split('R"HTML(')[1].split(')HTML";')[0];
(async()=>{
  const browser=await chromium.launch({executablePath:process.env.CHROME_PATH,headless:true});
  const devices=['卧室','书房','客厅','儿童房','走廊','露台'].map((name,i)=>({
    name,unit:i+1,model:i<3?'AirWater A3S':'AirPro',online:i!==5
  }));
  const rules=devices.map(()=>[]), edits=[], errors=[];
  const page=await browser.newPage({viewport:{width:375,height:870},isMobile:true});
  try{
    page.on('pageerror',e=>errors.push(e.message));
    page.on('dialog',async d=>d.accept());
    await page.route('http://controller.test/**',route=>{
      const req=route.request(), url=new URL(req.url());
      const unit=Number(url.searchParams.get('unit'));
      if(url.pathname==='/')return route.fulfill({contentType:'text/html',body:html});
      if(url.pathname==='/api/ota'){
        assert.equal(req.headers()['x-ota-key'],'a'.repeat(32));
        assert.equal(req.postDataBuffer().length,70000);
        return route.fulfill({status:403,body:'升级码或请求来源不正确'});
      }
      if(url.pathname==='/api/layout'){
        assert.equal(req.method(),'POST');
        assert.equal(url.search,'');
        assert.equal(req.headers()['x-openairmx'],'1');
        const layout=JSON.parse(req.postData());
        assert.deepEqual(layout.map(d=>d.unit).sort(),[1,2,3,4,5,6]);
        devices.splice(0,6,...layout.map(item=>({...devices.find(d=>d.unit===item.unit),...item})));
        return route.fulfill({json:{}});
      }
      assert(unit>=1&&unit<=6);
      const d=devices.find(d=>d.unit===unit);
      if(url.pathname==='/api/state')return route.fulfill({json:{
        ...d,devices,version:'0.5.0',clock:true,paired:true,power:true,mode:1,canControl:d.online,
        canSetTarget:true,humidity:45,temperature:21,fan:40,rpm:720,heat:0,denoise:1,
        g4:60,carbon:48,hepa:90,co2:680,pm25:12,countdown:null
      }});
      if(url.pathname==='/api/weekly'){
        if(req.method()==='POST')rules[unit-1]=JSON.parse(req.postData());
        return route.fulfill({json:rules[unit-1]});
      }
      if(url.pathname==='/api/adjust')edits.push([unit,JSON.parse(req.postData())]);

      return route.fulfill({json:{}});
    });
    await page.goto('http://controller.test/');
    await page.locator('#oa-devices a').first().waitFor();
    assert.equal(await page.locator('#oa-devices a').count(),6);
    assert.equal(await page.locator('[data-mode=turbo]').isVisible(),false);
    await page.getByRole('link',{name:/儿童房/}).click();
    await page.locator('#oa-pro-info').waitFor();
    assert.equal(await page.locator('#oa-water').innerText(),'720 rpm');
    assert.equal(await page.locator('#oa-current').innerText(),'40%');
    assert.equal(await page.locator('#oa-g4').innerText(),'60%');
    assert.equal(await page.locator('[data-target="45"]').isVisible(),false);
    assert.match(await page.locator('#oa-monitor').innerText(),/680 ppm/);
    assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true);
    if (process.env.OA_PREVIEW) await page.screenshot({path:process.env.OA_PREVIEW,fullPage:true});
    await page.locator('[data-mode=turbo]').click();
    await page.waitForFunction(()=>!document.querySelector('#oa-denoise').disabled);
    await page.locator('#oa-denoise').click();
    await page.locator('#oa-add').click();
    assert.deepEqual(edits,[[4,{kind:'mode',value:3}],[4,{kind:'denoise',value:0}]]);
    await page.locator('#oa-start-mode').click();
    await page.locator('#oa-menu').getByText('智能').click();
    assert.equal(await page.locator('#oa-start-value').isVisible(),false);
    await page.locator('#oa-start-mode').click();
    await page.locator('#oa-menu').getByText('强力').click();
    await page.locator('.oa-save').click();
    await page.locator('.oa-rule').waitFor();
    assert.deepEqual(rules[3],[{minute:420,days:127,on:true,enabled:true,mode:3}]);
    await page.getByText('设备设置',{exact:true}).click();
    assert.equal(await page.locator('#oa-lock').isVisible(),false);
    await page.locator('#oa-manage').click();
    await page.locator('#oa-manager').waitFor();
    assert.equal(await page.locator('#oa-dashboard').isVisible(),false);
    await page.fill('[data-unit="4"] input','客厅新风');
    await page.locator('[data-unit="4"] [data-up]').click();
    await page.locator('[data-unit="4"] [data-up]').click();
    await page.locator('[data-unit="4"] [data-up]').click();
    assert(await page.locator('[data-unit="4"] [data-up]').isDisabled());
    await page.waitForTimeout(1100);
    await page.locator('#oa-layout-save').click();
    await page.waitForFunction(()=>document.title.includes('客厅新风'));
    await page.reload();
    await page.locator('#oa-devices a').first().waitFor();
    assert.equal(await page.locator('#oa-devices a').first().innerText(),'客厅新风');
    assert.equal(await page.locator('#oa-devices [aria-current]').getAttribute('href'),'?unit=4');
    await page.locator('#oa-list .oa-rule').waitFor();
    await page.locator('#oa-manage').click();
    await page.fill('[data-unit="4"] input','不保存');
    await page.locator('[data-unit="4"] [data-down]').click();
    await page.locator('#oa-return').click();
    await page.locator('#oa-dashboard').waitFor();
    assert.equal(await page.locator('#oa-devices a').first().innerText(),'客厅新风');
    await page.getByRole('link',{name:/书房/}).click();
    await page.locator('#oa-list .oa-muted').waitFor();
    assert.equal(rules[1].length,0);
    await page.locator('#oa-update summary').click();
    await page.setInputFiles('#oa-file',{name:'test.bin',mimeType:'application/octet-stream',buffer:Buffer.alloc(70000)});
    await page.fill('#oa-key','a'.repeat(32));
    await page.locator('#oa-ota-form button').click();
    await page.waitForFunction(()=>document.querySelector('#oa-upgrade-status').textContent.includes('不正确'));
    assert.equal(await page.inputValue('#oa-key'),'');
    assert.deepEqual(errors,[]);
    console.log('PASS mobile device switching, AirPro controls, no cross-device schedules, renaming, OTA errors');
  } finally {await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
