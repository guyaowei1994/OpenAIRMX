const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {chromium} = require(process.env.PLAYWRIGHT_MODULE || 'playwright');
const html = fs.readFileSync(path.join(__dirname,'../OpenAIRMX/Page.h'),'utf8').split('R"HTML(')[1].split(')HTML";')[0];
const state = {online:true,paired:true,canControl:true,pending:false,clock:true,waterType:1,refreshSupported:true,
  mode:1,power:true,humidity:46.2,temperature:22.6,water:64,externalHumidity:true,canSetTarget:true,
  target:50,fan:45,countdown:null,countdownResult:'',weeklyResult:'',homeStatus:'unconfigured'};
let rules = [], adjusted, homeChanged;
(async () => {
  const browser = await chromium.launch({executablePath:process.env.CHROME_PATH,headless:true});
  try {
    const page = await browser.newPage({viewport:{width:340,height:900}});
    const errors=[];
    page.on('pageerror',err=>errors.push(err.message));
    await page.route('http://192.168.4.1/**',route=>{
      const req = route.request();
      const path = new URL(req.url()).pathname;
      if (path === '/') return route.fulfill({contentType:'text/html',body:html});
      if (path === '/api/state') return route.fulfill({json:state});
      if (path === '/api/weekly') {
        if (req.method() === 'POST') rules = JSON.parse(req.postData());
        return route.fulfill({json:rules});
      }
      if (path === '/api/home') {
        homeChanged = JSON.parse(req.postData());
        state.homeStatus = 'connecting';
        return route.fulfill({json:{}});
      }
      if (path === '/api/adjust') {
        adjusted = JSON.parse(req.postData());
        if(adjusted.kind==='mode')state.mode=adjusted.value;
        if(adjusted.kind==='fan')state.fan=adjusted.value;
        if(adjusted.kind==='target')state.target=adjusted.value;
        return route.fulfill({json:{}});
      }
      if (path === '/api/countdown') {
        state.countdownMinutes = Number(req.postData());
        state.countdown = state.countdownMinutes ? state.countdownMinutes*60 : null;
        return route.fulfill({json:{}});
      }
      return route.fulfill({status:404});
    });
    await page.goto('http://192.168.4.1/');
    const choose = async (selector,label) => {
      await page.locator(selector).click();
      await page.locator('#oa-menu').getByRole('button',{name:label,exact:true}).click();
    };
    const setTime = async (hours,minutes) => {
      const hour = page.getByRole('spinbutton',{name:'小时',exact:true});
      const minute = page.getByRole('spinbutton',{name:'分钟',exact:true});
      await hour.press('Home');
      for (let i=0;i<hours;i++) await hour.press('ArrowDown');
      await minute.press('Home');
      for (let i=0;i<minutes;i++) await minute.press('ArrowDown');
    };
    await page.locator('#oa-add').click();
    const dialog = page.getByRole('dialog', {name:'新增定时'});
    assert.equal(await dialog.evaluate(el=>el.matches(':modal')),true);
    assert.equal(await page.locator('.oa-hero').isVisible(),true);
    await setTime(22,30);
    await choose('#oa-action','关机');
    await choose('#oa-repeat','周一至周五');
    await page.getByRole('button',{name:'保存',exact:true}).click();
    await page.locator('.oa-rule').waitFor();
    assert.deepEqual(rules,[{minute:1350,days:31,on:false,enabled:true}]);
    const edit = page.locator('.oa-edit').first();
    await edit.click();
    assert.equal(await page.getByRole('dialog',{name:'编辑定时'}).isVisible(),true);
    await page.getByRole('spinbutton',{name:'小时',exact:true}).press('ArrowUp');
    await page.keyboard.press('Escape');
    assert.equal(await edit.evaluate(el=>document.activeElement===el),true);
    assert.equal(rules[0].minute,1350);
    await page.locator('#oa-add').click();
    await choose('#oa-start-mode','手动');
    await choose('#oa-start-value','3 档');
    await page.getByRole('button',{name:'保存',exact:true}).click();
    await page.locator('#oa-dialog').waitFor({state:'hidden'});
    assert.deepEqual(rules[1],{minute:420,days:127,on:true,enabled:true,mode:0,value:60});
    await page.reload();
    assert.match(await page.locator('.oa-rule').first().innerText(),/07:00[\s\S]*手动 3档/);
    assert.match(await page.locator('.oa-rule').last().innerText(),/22:30[\s\S]*周一至周五/);
    assert.equal(await page.locator('#oa-current').innerText(),'46.2%');
    assert.equal(await page.locator('#oa-source').innerText(),'外置传感器');
    await page.getByRole('button',{name:'手动',exact:true}).click();
    await page.locator('[data-fan="60"]').waitFor();
    assert.deepEqual(adjusted,{kind:'mode',value:0});
    await page.locator('[data-fan="60"]').click();
    await page.waitForFunction(()=>document.querySelector('[data-fan="60"]').getAttribute('aria-pressed')==='true');
    assert.deepEqual(adjusted,{kind:'fan',value:60});
    await page.locator('#oa-countdown').selectOption('30');
    await page.waitForFunction(()=>/^00:(30:00|29:5[0-9])$/.test(document.querySelector('#oa-countdown-clock').textContent));
    assert.equal(state.countdown,1800);
    await page.reload();
    await page.waitForFunction(()=>document.querySelector('#oa-countdown').value==='30');
    await page.locator('#oa-countdown').selectOption('');
    await page.waitForFunction(()=>document.querySelector('#oa-countdown-clock').textContent==='--:--:--');
    state.countdownResult='failed';
    await page.waitForFunction(()=>document.querySelector('#oa-countdown-label').textContent.includes('未确认'));
    assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true);
    await page.getByText('家庭 Wi-Fi',{exact:true}).click();
    await page.locator('#oa-ssid').fill('Test Home');
    await page.locator('#oa-wifi-key').fill('example-only');
    await page.getByRole('button',{name:'连接',exact:true}).click();
    await page.waitForFunction(()=>document.querySelector('#oa-home-state').textContent.includes('正在连接'));
    state.homeStatus = 'rejected';
    await page.waitForFunction(()=>document.querySelector('#oa-home-state').textContent.includes('拒绝'));
    state.homeStatus = 'connected';
    state.homeIP = '192.168.110.80';
    await page.waitForFunction(()=>document.querySelector('#oa-home-link').href==='http://192.168.110.80/');
    assert.match(await page.locator('#oa-home-state').innerText(),/已连上/);
    assert.deepEqual(homeChanged,{ssid:'Test Home',password:'example-only'});
    await page.waitForFunction(()=>document.querySelector('#oa-wifi-key').value==='');
    Object.assign(state,{mode:5,canControl:false,canRecover:true,power:false});
    await page.waitForFunction(()=>document.querySelector('#oa-device-message').textContent.includes('重新开机'));
    assert.equal(await page.locator('#oa-power').isEnabled(),true);
    assert.equal(await page.getByRole('button',{name:'智能',exact:true}).isEnabled(),true);
    assert.equal(await page.locator('#oa-countdown').isDisabled(),true);
    assert.equal(await page.locator('#oa-lock').isDisabled(),true);
    state.canRecover=false;
    await page.waitForFunction(()=>document.querySelector('#oa-power').disabled);
    assert.deepEqual(errors,[]);
    console.log('PASS firmware page: real API contract, telemetry, weekday persistence, mode, countdown reload/cancel/failure and mobile width');
  } finally {await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
