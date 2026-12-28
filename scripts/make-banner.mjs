// The README / ficsit.app banner, the 1024px logo, the tier line-ups and the route window (docs/media), from
// scripts/render-looks.py's "clear" renders, trimmed into docs/media/render-<machine><tier>.png.
// Run: node scripts/make-banner.mjs   (see brand.mjs for what it needs, and OpenSans Bold, the game's own font, for the route window: FONT)
import {readFileSync} from 'node:fs';
import {banner, draw, lineup, logo, plain} from './brand.mjs';
const FONT = process.env.FONT ?? new URL('../../teleportlogistics/assets/vendor/OpenSans/OpenSans-Bold.ttf', import.meta.url).pathname;
const render = n => `docs/media/render-Hyper${n}.png`, ink = '#064E78';
const TIER = ['Mk1', 'Mk2', 'Mk3', 'Mk4', 'Mk5', 'Mk6', 'Flux'];
const tiers = (machine, kind, notes, picture) => lineup(ink, notes.map((note, t) => [render(machine + TIER[t]), TIER[t].replace('Mk', 'Mk.'), note, {kind}]), {cell: 195, picture});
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
await draw({
  'banner.png': banner({name: 'Hyperdrones', tagline: 'Faster drones with advanced multi-stop routes', floor: '#9FDBF2', ink,
    models: [[render('DronePortMk4'), 46, 0, 104, 'flat'], [render('DroneMk5'), 112, 74, 92, 'air'], [render('DroneFlux'), 0, 58, 104, 'air']]}),
  'logo.png': logo([[render('DronePortMk4'), 10, 0, 84, 'flat'], [render('DroneFlux'), 0, 56, 104, 'air']]),
  'lineup-drones.png': [860, 390, tiers('Drone', 'air', ['18 stacks, 1.5× the speed', '27 stacks, 2×', '36 stacks, 3×', '54 stacks, 4×', '72 stacks, 6×', '90 stacks, 8×', '180 stacks, 16×'], 110)],
  'lineup-ports.png': [860, 480, tiers('DronePort', 'flat', [150, 200, 300, 450, 650, 900, '1,800'].map(power => `${power} MW`), 160)],
  'route.png': [1040, 620, plain(`<div style="display:flex;align-items:center;justify-content:center;height:100%">${ROUTE}</div>`)],
}, `@font-face{font-family:Plate;src:url(data:font/ttf;base64,${readFileSync(FONT, 'base64')});font-weight:700}`);
