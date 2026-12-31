// The route diagrams on the wiki (docs/wiki/images/diagram-*.png), in the line-ups' look. Run: node scripts/make-wiki-diagrams.mjs   (needs: see brand.mjs)
import {draw, load, plain, text} from './brand.mjs';
const W = 860, ink = '#064E78', orange = '#C4620F', grey = '#8A9BA5', green = '#2C7A3F';
const port = tier => `docs/media/render-HyperDronePort${tier}.png`, drone = tier => `docs/media/render-HyperDrone${tier}.png`;
const picture = (file, x, y, w) => { const m = load(file); return `<img class=p src="${m.url}" style="left:${x - w / 2}px;top:${y - w * m.shape / 2}px;width:${w}px">`; };
const words = (x, y, size, colour, body, weight = 650) => text(`left:${x}px;top:${y}px;transform:translateX(-50%);text-align:center;font:${weight} ${size}px/1.3 Brand;color:${colour}`, body);
// A port with its name and notes under it. x, y: the middle of its picture.
const stop = ({x, y, name, notes = [], tier = 'Mk4', w = 150}) => picture(port(tier), x, y, w)
  + words(x, y + w * load(port(tier)).shape / 2 + 6, 24, ink, name, 850)
  + notes.map((n, i) => words(x, y + w * load(port(tier)).shape / 2 + 38 + i * 23, 17, n.colour ?? ink, n.text ?? n)).join('');
// A flight: a curve from a to b, bulging to its left by bend; head at its end, and a label in its middle.
const mid = ({a, b, bend = 0}) => { const dx = b[0] - a[0], dy = b[1] - a[1], l = Math.hypot(dx, dy); return [(a[0] + b[0]) / 2 + dy / l * bend, (a[1] + b[1]) / 2 - dx / l * bend]; };
const line = f => { const m = mid(f), c = [2 * m[0] - (f.a[0] + f.b[0]) / 2, 2 * m[1] - (f.a[1] + f.b[1]) / 2], colour = f.colour ?? ink;
  return `<path d="M${f.a} Q${c} ${f.b}" fill="none" stroke="${colour}" stroke-width="${f.width ?? 3.5}" ${f.dash ? 'stroke-dasharray="9 8"' : ''} marker-end="url(#h${colour.slice(1)})"/>`; };
const badge = f => { const m = mid(f); return f.label ? `<div class=p style="left:${m[0]}px;top:${m[1]}px;transform:translate(-50%,-50%);background:${f.colour ?? ink};color:#fff;font:750 17px/1 Brand;padding:6px 10px;border-radius:15px;white-space:nowrap">${f.label}</div>` : ''; };
const flights = (h, list) => `<svg class=p style="left:0;top:0" width="${W}" height="${h}"><defs>${[ink, orange, grey, green].map(c => `<marker id="h${c.slice(1)}" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="4.6" markerHeight="4.6" orient="auto"><path d="M0 0L10 5L0 10z" fill="${c}"/></marker>`).join('')}</defs>${list.map(line).join('')}</svg>` + list.map(badge).join('');
// How much of its target a stop has.
const bar = (x, y, part, colour) => `<div class=p style="left:${x - 70}px;top:${y}px;width:140px;height:14px;border:2px solid ${ink};border-radius:7px;overflow:hidden"><div style="width:${part * 100}%;height:100%;background:${colour}"></div></div>`;
const picked = (x, y, w, h) => `<div class=p style="left:${x - w / 2}px;top:${y}px;width:${w}px;height:${h}px;border:3px solid ${orange};border-radius:14px;background:#FFF6EC"></div>`;
const out = Object.fromEntries(Object.entries({
  // One stop a trip: there and back, then the next.
  'diagram-trips': [470, h => flights(h, [
    {a: [345, 130], b: [140, 272], bend: -22, label: '1'}, {a: [190, 280], b: [370, 178], bend: -22, label: '2', dash: true},
    {a: [405, 192], b: [405, 282], label: '3'}, {a: [455, 282], b: [455, 192], label: '4', dash: true},
    {a: [515, 130], b: [720, 272], bend: 22, label: '5'}, {a: [670, 280], b: [490, 178], bend: 22, label: '6', dash: true}])
    + stop({x: 430, y: 85, name: '', w: 160}) + words(610, 50, 24, ink, 'Home port', 850) + words(130, 50, 17, ink, 'Solid: flying out<br>Dashed: flying home')
    + [150, 430, 710].map((x, i) => stop({x, y: 345, name: `Stop ${i + 1}`, w: 120})).join('')],
  'diagram-stock': [500, h => picked(430, 268, 236, 220) + flights(h, [{a: [430, 192], b: [430, 280], colour: orange, width: 5}])
    + stop({x: 430, y: 85, name: '', w: 160}) + words(610, 50, 24, ink, 'Iron Hub', 850) + words(610, 84, 17, ink, 'Next: Motor Plant')
    + picture(drone('Mk4'), 330, 225, 110)
    + [['Steel Works', '5,000 of 10,000', .5, 150], ['Motor Plant', '1,000 of 4,000', .25, 430], ['Frame Factory', '1,900 of 2,000', .95, 710]].map(([name, has, part, x]) =>
      stop({x, y: 338, name, notes: [has], w: 120}) + bar(x, 462, part, part === .25 ? orange : grey)).join('')],
  'diagram-collect': [500, h => picked(430, 268, 236, 220) + flights(h, [{a: [430, 280], b: [430, 192], colour: orange, width: 5}])
    + stop({x: 430, y: 85, name: '', tier: 'Mk3', w: 160}) + words(610, 50, 24, ink, 'Iron Hub', 850) + words(610, 84, 17, ink, 'A full load is 36 stacks')
    + picture(drone('Mk3'), 330, 225, 110)
    + [['Coal Ridge', '12 stacks waiting', 12 / 36, 150], ['Quartz Cave', '36 stacks waiting', 1, 430], ['Sulfur Lake', '29 stacks waiting', 29 / 36, 710]].map(([name, has, part, x]) =>
      stop({x, y: 338, name, notes: [has], tier: 'Mk3', w: 120}) + bar(x, 462, part, part === 1 ? orange : grey)).join('')],
  'diagram-swap': [250, h => flights(h, [{a: [265, 95], b: [595, 95], bend: 26, label: 'Iron plates'}, {a: [595, 150], b: [265, 150], bend: 26, label: 'Motors', colour: orange}])
    + stop({x: 160, y: 110, name: 'Iron Hub', tier: 'Mk2', w: 170}) + stop({x: 700, y: 110, name: 'Motor Plant', tier: 'Mk2', w: 170})],
  'diagram-share': [280, h => flights(h, [{a: [240, 105], b: [335, 105], colour: orange, width: 5}])
    + stop({x: 140, y: 105, name: 'Iron Hub', notes: [{text: 'On its way with 10,800', colour: orange}]})
    + stop({x: 430, y: 105, name: 'Motor Plant', notes: ['Has 2,000 of 10,000']})
    + stop({x: 720, y: 105, name: 'North Outpost', notes: ['Waits: every stop', 'has what it needs']}) + picture(drone('Mk4'), 287, 65, 90)],
}).map(([name, [height, body]]) => [`../wiki/images/${name}.png`, [W, height, plain(body(height)), 1.8]]));
await draw(out);
