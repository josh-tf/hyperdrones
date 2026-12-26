// The README / ficsit.app banner, the logo, the tier line-ups and the route window (docs/media), in the sister mods' style, from
// scripts/render-looks.py's "clear" renders, trimmed into docs/media/render-<machine><tier>.png.
// Run: node scripts/make-banner.mjs   (needs Playwright's Chromium; OpenSans Bold from FONT)
import {readFile} from 'node:fs/promises';
const env = process.env;
const {chromium} = await import(env.PLAYWRIGHT ?? 'playwright');
const FONT = env.FONT ?? new URL('../../teleportlogistics/assets/vendor/OpenSans/OpenSans-Bold.ttf', import.meta.url).pathname;
const media = new URL('../docs/media/', import.meta.url).pathname;
const b64 = async p => (await readFile(p)).toString('base64');
const img = async n => `data:image/png;base64,${await b64(media + `render-Hyper${n}.png`)}`;
const colours = ['#28d7ff', '#ffaa1e', '#ff32c8', '#46ff5a', '#ff3c2d', '#965aff', '#ebf0ff'];
const TIER = ['Mk1', 'Mk2', 'Mk3', 'Mk4', 'Mk5', 'Mk6', 'Flux'];
const lineup = async (kind, notes) => `<div style="height:100%;display:flex;flex-wrap:wrap;align-items:flex-end;align-content:space-evenly;justify-content:center;gap:0 14px;padding:10px">
  ${(await Promise.all(notes.map(async (note, t) => `<div style="width:195px;text-align:center;white-space:nowrap"><img src="${await img(kind + TIER[t])}" style="width:185px">
  <div style="font:700 16px Plate;color:${colours[t]};margin-top:10px">${TIER[t].replace('Mk', 'Mk.')}</div><div style="font:700 12px Plate;color:#9fb3c3;margin-top:3px">${note}</div></div>`))).join('')}</div>`;
// The route window as HyperdronesWidget.cpp lays it out (980 wide). Font sizes there x 1.2 are pixels here.
const line = (size, colour, text, more = '') => `<div style="font:700 ${size * 1.2}px/1.36 Plate;color:${colour};white-space:nowrap;${more}">${text}</div>`;
const button = (text, on = false, more = '') => `<div style="background:${on ? '#aa601a' : '#414141'};padding:5px 10px;text-align:center;${more}">${line(14, '#e8e8e8', text)}</div>`;
const field = (text, hint = false, more = '') => `<div style="background:#141414;padding:3px 12px;${more}">${line(16, hint ? '#777' : '#e8e8e8', text)}</div>`;
const caption = text => line(12, '#adadad', text, 'margin-bottom:6px');
const panel = (body, more = '') => `<div style="background:#333;padding:14px;${more}">${body}</div>`;
const row = (body, more = '') => `<div style="display:flex;align-items:center;gap:6px;${more}">${body}</div>`;
const stop = ([name, cargo, keep], i) => row(`<div style="flex:1">${line(14, '#e8e8e8', `${i + 1}. ${name}`)}</div>${button(cargo, false, 'width:104px')}
  <div style="width:104px;${keep == null ? 'visibility:hidden' : ''}">${field(keep || 'Until full', !keep)}</div>${['▲', '▼', '×'].map(each => button(each)).join('')}`, 'margin-bottom:6px');
const port = ([name, distance]) => row(`<div style="flex:1">${line(14, '#e8e8e8', name)}</div>${line(12, '#adadad', distance)}${button('Add')}`, 'margin-bottom:6px');
const ROUTE = `<div style="width:980px;background:#202021;font-size:0">
  ${row(`<div style="flex:1;padding:0 16px">${line(18, '#e8e8e8', 'Hyper Drone Port Mk.4')}</div>${button('×', false, 'width:54px;height:42px;padding-top:9px')}`, 'background:#3e3e3e')}
  <div style="padding:8px">${panel(row(`<div style="flex:1">${line(16, '#e8e8e8', 'Iron Hub')}</div>${line(14, '#e8963c', 'Serving Steel Works')}`), 'padding:10px 16px')}
  <div style="display:flex;gap:8px;margin:8px 0">${panel(caption('STOPS, AND THE ITEMS TO KEEP AT EACH') + [['Steel Works', 'Drop off', '2400'], ['Motor Plant', 'Both', ''], ['Coal Ridge', 'Pick up'], ['Oil Coast', 'Drop off', '900']].map(stop).join(''), 'flex:1.35;height:264px')}
    ${panel(caption('OTHER PORTS') + field('Search', true, 'margin-bottom:8px') + [['Quartz Cave', '412 m'], ['North Outpost', '1,280 m'], ['Desert Refinery', '2,065 m']].map(port).join(''), 'flex:1')}</div>
  ${panel(row(`<div style="margin-right:14px">${caption('NEXT STOP')}${row(button('In turn') + button('Lowest stock', true))}</div><div style="flex:1;margin-right:8px">${caption('WAIT FOR A LOAD OF (%)')}${field('80')}</div>
    <div style="flex:1">${caption('BUT NO LONGER THAN (S)')}${field('120')}</div>`))}
  ${panel(row(button('Save', true, 'width:140px') + button('Port menu') + `<div style="flex:1;padding-left:8px">${line(12, '#adadad', 'E or Esc closes without saving')}</div>` + button('Cancel')), 'margin-top:8px;padding:10px 14px')}</div></div>`;
const css = `@font-face{font-family:Plate;src:url(data:font/ttf;base64,${await b64(FONT)});font-weight:700}
*{box-sizing:border-box}body{margin:0;overflow:hidden;font-family:Arial,sans-serif;
background:#1a2733;background-image:linear-gradient(rgba(255,255,255,.06) 1px,transparent 1px),linear-gradient(90deg,rgba(255,255,255,.06) 1px,transparent 1px),linear-gradient(rgba(255,255,255,.025) 1px,transparent 1px),linear-gradient(90deg,rgba(255,255,255,.025) 1px,transparent 1px);background-size:100px 100px,100px 100px,20px 20px,20px 20px}
img{filter:drop-shadow(0 14px 18px rgba(0,0,0,.45))}.t{font:700 66px/1 Plate;color:#f2f4f6;text-shadow:0 4px 10px #0009}`;
const [PORT, FLUX, MK4] = await Promise.all(['DronePortMk6', 'DroneFlux', 'DroneMk4'].map(img));
const pages = {
  'banner.png': [1600, 400, `<div style="display:flex;align-items:center;justify-content:space-between;height:100%;padding:0 40px 0 90px">
    <div><div style="font:700 14px Plate;letter-spacing:.3em;color:#7f97aa;margin-bottom:18px">SCHEMATIC // TRANSPORT</div>
      <div style="font:700 88px/1 Plate;letter-spacing:.055em;color:#f2f4f6">HYPERDRONES</div>
      <div style="white-space:nowrap;font-size:26px;color:#c9d6e0;margin-top:20px">Faster drones, bigger loads, and routes with many stops.</div>
      <div style="height:6px;width:340px;margin-top:22px;border-radius:3px;background:linear-gradient(90deg,${colours.join(',')})"></div></div>
    <div style="position:relative;width:640px;height:400px"><img src="${PORT}" style="position:absolute;right:0;bottom:14px;width:390px">
      <img src="${FLUX}" style="position:absolute;left:0;top:34px;width:370px"><img src="${MK4}" style="position:absolute;left:20px;bottom:30px;width:230px"></div></div>`],
  'logo.png': [512, 512, `<div style="position:relative;height:100%;text-align:center"><div class=t style="position:absolute;top:26px;width:100%;font-size:62px">HYPERDRONES</div>
    <img src="${PORT}" style="position:absolute;right:16px;top:150px;width:330px"><img src="${FLUX}" style="position:absolute;left:8px;top:104px;width:350px">
    <div class=t style="position:absolute;bottom:22px;width:100%;font-size:38px;white-space:nowrap">ONE DRONE, MANY STOPS</div></div>`],
  'lineup-drones.png': [860, 390, await lineup('Drone', ['18 stacks, 1.5× the speed', '27 stacks, 2×', '36 stacks, 3×', '54 stacks, 4×', '72 stacks, 6×', '90 stacks, 8×', '180 stacks, 16×'])],
  'lineup-ports.png': [860, 480, await lineup('DronePort', [150, 200, 300, 450, 650, 900, '1,800'].map(power => `${power} MW`))],
  'route.png': [1040, 660, `<div style="display:flex;align-items:center;justify-content:center;height:100%">${ROUTE}</div>`],
};
const browser = await chromium.launch(env.CHROME ? {executablePath: env.CHROME} : {});
await Promise.all(Object.entries(pages).map(async ([name, [width, height, body]]) => {
  const page = await browser.newPage({viewport: {width, height}, deviceScaleFactor: 2});
  await page.setContent(`<style>${css}body{width:${width}px;height:${height}px}</style>${body}`);
  await page.evaluate(() => document.fonts.ready);
  await page.screenshot({path: media + name});
}));
await browser.close();
console.log(Object.keys(pages).join(', '), 'written');
