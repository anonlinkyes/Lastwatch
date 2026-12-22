// Lastwatch botanical atlas. Run with "node Tools/CanopyAtlas.cjs".
// Every branch, vein and blade comes from these drawings. No image input,
// dependencies, project build or editor required. See Canopy.h for UVs.
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const target = path.join(__dirname, '..', 'Saved', 'Checks', 'CanopySource', 'T_Canopy.tga');
const tile = 1024, size = 4 * tile, aa = 2, pitch = tile * aa;
const { sin, cos, abs, min, max, hypot, sqrt, PI, floor, ceil } = Math;
let seed = 0;
function random(a = 0, b = 1) {
    seed ^= seed << 13; seed ^= seed >>> 17; seed ^= seed << 5;
    return a + (b - a) * ((seed >>> 0) / 4294967296);
}
const mix = (a, b, t) => a + (b - a) * t;
const point = (a, b, t) => [mix(a[0], b[0], t), mix(a[1], b[1], t)];
const step = (a, angle, length) => [a[0] + sin(angle) * length, a[1] + cos(angle) * length];
const move = (p, x, y) => [p[0] + x, p[1] + y];
const angle = (a, b) => Math.atan2(b[0] - a[0], b[1] - a[1]);
const bend = (a, b, offset) => step(point(a, b, .5), angle(a, b) + PI * .5, offset);
const at = (a, k, b, t) => point(point(a, k, t), point(k, b, t), t);
const signs = [-1, 1];
const base = [0, 0];

// Colour interpolates over each side of a stroke. The spine darkens one
// face and picks up light along the opposite edge. One y-up canvas unit
// is approximately one finished texel.
let paint = [];
function face(a, b, c, x, y = x, z = x) {
    paint.push(a[0], a[1], b[0], b[1], c[0], c[1], x, y, z);
}
function stroke(a, b, width, shade, tip = shade + 18, end = .15, curve = 0, steps = 3,
                profile = t => 1 - t, bevel = 10) {
    const k = bend(a, b, curve);
    let prev, left, right, tone;
    for (let i = 0; i <= steps; ++i) {
        const t = i / steps, p = at(a, k, b, t);
        const turn = angle(point(a, k, t), point(k, b, t)) + PI / 2;
        const w = .5 * (end + width * profile(t));
        const l = step(p, turn, -w), r = step(p, turn, w);
        const value = mix(shade, tip, t);
        if (i) {
            face(prev, left, l, tone, tone - bevel, value - bevel);
            face(prev, l, p, tone, value - bevel, value);
            face(prev, right, r, tone + bevel, tone, value);
            face(prev, r, p, tone + bevel, value, value + bevel);
        }
        prev = p; left = l; right = r; tone = value;
    }
}
const blade = t => (.44 + .56 * sin(PI * sqrt(t))) * (1 - t * t);
const feather = t => .24 * (1 - t) + .96 * sin(PI * t ** .8) ** .65;
function lance(p, theta, length, width, tone, arc, detail = 5) {
    const tip = step(p, theta, length);
    stroke(p, tip, width, tone - 18, tone + 24, .15, arc, detail, blade, 14);
    if (width > 16)
        stroke(p, tip, width * .046, tone + 14, tone + 39, .28, arc, detail);
    return tip;
}

function rasterize(index, file) {
    // Fit each plant independently while keeping the root on the central
    // axis. The transparent border protects adjacent tiles down the mips.
    let extent = 0, peak = 0, foot = 0;
    for (let i = 0; i < paint.length; i += 9)
        for (let j = i; j < i + 6; j += 2) {
            extent = max(extent, abs(paint[j]));
            peak = max(peak, paint[j + 1]); foot = min(foot, paint[j + 1]);
        }
    const sx = (pitch / 2 - aa * 24) / extent, sy = (pitch - aa * 39) / (peak - foot);
    const X = x => x * sx + pitch / 2, Y = y => pitch - aa * 12 - (y - foot) * sy;
    const buffer = new Uint8ClampedArray(pitch * pitch);
    for (let i = 0; i < paint.length; i += 9) {
        const x = X(paint[i]), y = Y(paint[i + 1]);
        const u = X(paint[i + 2]), v = Y(paint[i + 3]);
        const e = X(paint[i + 4]), f = Y(paint[i + 5]);
        const b = u - x, c = e - x, d = v - y, g = f - y;
        const det = b * g - c * d;
        if (abs(det) < .00001) continue;
        const x0 = floor(min(x, u, e)), x1 = ceil(max(x, u, e));
        const y0 = floor(min(y, v, f)), y1 = ceil(max(y, v, f));
        const delta1 = g / det, delta2 = -d / det;
        const s = paint[i + 6], ds = paint[i + 7] - s, dt = paint[i + 8] - s;
        for (let j = y0; j < y1; ++j) {
            let m = ((x0 + .5 - x) * g - (j + .5 - y) * c) / det;
            let n = ((j + .5 - y) * b - (x0 + .5 - x) * d) / det;
            let k = pitch * j + x0;
            for (let l = x0; l < x1; ++l, ++k, m += delta1, n += delta2)
                if (m >= -1e-7 && n >= -1e-7 && m + n <= 1.0000001)
                    buffer[k] = s + ds * m + dt * n;
        }
    }

    const blue = index === 3 || index === 7;
    let area = 0, sum = 0;
    for (let y = 0; y < tile; ++y) {
        const row = floor(index / 4) * tile + y;
        let offset = 18 + (row * size + (index % 4) * tile) * 4;
        const wash = 4 * sin(y * .027 + index) + 3 * sin(y * .17);
        for (let x = 0; x < tile; ++x, offset += 4) {
            const i = pitch * y * 2 + x * 2;
            const a = buffer[i], b = buffer[i + 1], c = buffer[i + pitch], d = buffer[i + pitch + 1];
            const samples = !!a + !!b + !!c + !!d;
            // Retain neutral pigment behind transparent areas to avoid
            // black haloes from bilinear filtering and coarser mip levels.
            if (samples === 0) { file.writeUInt32LE(0x00cad1cf, offset); continue; }
            const grain = wash + 5 * sin(x * .073 + y * .033) + 3 * sin(x * .19 - y * .117)
                + 2.5 * sin(x * .73 + y * .39) + random(-5, 5);
            const light = min(248, max(108, (a + b + c + d) / samples + grain));
            const warmth = blue ? -4 : (light - 191) * .12 + 3;
            file[offset] = min(255, light - warmth * 1.45);
            file[offset + 1] = min(255, light + 2.5);
            file[offset + 2] = min(255, light + warmth * .69);
            file[offset + 3] = [0, 64, 128, 191, 255][samples];
            sum += light * samples; area += samples;
        }
    }
    console.log(index.toString().padStart(2), names[index].padEnd(16),
        'coverage', (25 * area / tile ** 2).toFixed(1) + '%', 'mean', (sum / area).toFixed(1));
    paint = [];
}

// Each conifer branch divides into shoots with pairs of side combs.
// Shade increases from the oldest shoots to the more sunlit tips.
function needles(a, b, width, shade) {
    const rot = angle(a, b), k = bend(a, b, random(-.24, .24) * width);
    stroke(a, b, width * .67, shade - 32, shade + 4, .25, 0, 5, blade);
    const n = max(7, Math.round(hypot(b[0] - a[0], b[1] - a[1]) / 9));
    for (let i = 0; i < n; ++i) {
        for (const s of signs) {
            const t = (i + random(.04, .85)) / n, p = at(a, k, b, t);
            const spread = width * (.43 + .26 * sin(PI * t)) * random(.71, 1.15);
            const end = step(p, rot + s * random(.36, 1.19) * (1 - .24 * t), spread * (1.3 - .47 * t));
            const value = shade + random(-25, 13) + t * 20;
            stroke(p, end, random(7, 14), value - 17, value + 22, .65, s * random(-5, 3), 2);
        }
    }
    stroke(a, b, 3, shade - 10, shade + 48, 1);
}
function conifer(type) {
    const snow = type === 3;
    const height = 900, endpoint = [random(-80, 42), height];
    const centre = bend(base, endpoint, type === 2 ? 112 : -47);
    const count = [10, 9, 11, 10][type];
    const stem = t => at(base, centre, endpoint, t);
    stroke(base, endpoint, 35, 116, 173, 3, type === 2 ? 112 : -47, 16);
    for (let i = 0; i < count; ++i) {
        for (const s of signs) {
            const t = .05 + .86 * (i + random(0, .59)) / count;
            const a = stem(t);
            const reach = (type === 2 && s < 0 ? .78 : 1) * random(.77, 1.1)
                * (1 - .57 * t + .22 * sin(PI * t));
            const dy = type === 1 ? random(28, 115) : random(89, 194);
            const bx = s * (type === 1 ? 440 : 382) * reach;
            const b = move(a, bx, dy + 81 * t);
            const k = move(point(a, b, .44), s * 15, -random(30, 98));
            const value = snow ? 148 : random(164, 196) + t * 27;
            const length = 116 * reach + 35;
            stroke(a, b, 17 * reach, value - 45, value + 11, 1, s * 38, 6);
            for (let j = 0; j <= 5; ++j) {
                const u = j / 6;
                const p = at(a,k,b,u), d = angle(point(a,k,u),point(k,b,u));
                const lift = 1.04 - .68 * u;
                const q = step(p, d - s * random(.46, 1.15) * lift, length * random(.71, 1.09));
                const r = step(p, d + s * random(.67, 1.35) * lift, length * random(.54, .97));
                needles(p, r, 54 * lift + 15, value - random(0, 19));
                needles(p, q, 58 * lift + 22, value + random(0, 16));
            }
            needles(at(a,k,b,.68), b, 52, value + 11);
            if (snow) {
                const p = at(a,k,b,.14), q = at(a,k,b,.88);
                stroke(p, q, 104, 202, 244, 3, s * 14, 11, feather, -11);
                for (let j = 0; j < 8; ++j) {
                    const u = (j + .15) / 9, drift=at(a,k,b,u);
                    stroke(drift, move(drift, s * random(39, 78), random(9, 60)), random(38, 84),
                        209, 245, 3, 8, 7, feather);
                }
            }
        }
        const p = stem(.02 + .88 * i / count);
        needles(p, step(p, random(-.42,.42), random(108, 206)), 104, snow ? 218 : random(194, 219));
    }
    needles(stem(.79), endpoint, 88, snow ? 233 : 221);
    if (!snow) for (let i = 1; i < count; i += 2) {
        const p = stem(.8 * i / count);
        needles(p, step(p, random(-.37, .46), 145), 84, random(213, 226));
    }
}

// Simple leaves have paired lobes, serrations, a pale centre vein and
// a broad painted shadow to either side. The last vein stops short of
// the tip. The wider maple leaves part into five deep lobes.
function leaf(p, rot, length, width, tone, maple) {
    const end = step(p, rot, length), k = bend(p, end, random(-.34, .34) * width);
    const lobe = maple ? [.0,.52,.92,.55,1,.55,.36,.39,.13,.0]
                       : [.0,.52,.78,.93,1,.92,.77,.51,.27,.0];
    for (const side of signs) {
        const value = tone + (side > 0 ? -14 : 6) + random(-6, 6);
        let prev = p, edge = p;
        const vein = [];
        for (let j=1;j<lobe.length;++j) {
            const t = j / (lobe.length - 1), spine = at(p,k,end,t);
            const slant = maple && (j===2 || j===4) ? .4 : .06;
            const rim = step(spine, rot + side * (PI * .5 - slant),
                .5 * width * lobe[j] * random(.87, 1.13));
            const tip = move(point(edge, rim, .61), side * .026 * width, .052 * length);
            const bright = value + 34 * t;
            face(prev, edge, tip, bright - 23, bright - 17, bright + 6);
            face(prev, tip, rim, bright - 23, bright + 6, bright - 13);
            face(prev, rim, spine, bright - 23, bright - 13, bright - 21);
            if (!(j%2)) vein.push([at(p,k,end,t*.62),rim,bright]);
            prev=spine; edge=rim;
        }
        if (width>55)
            for (const [u,v,w] of vein) stroke(u,v,length*.014,w+12,w-11,.25,side*length*.036,3);
    }
    stroke(p,end,length*.021,tone+12,tone+28,.23,random(-.014,.014)*length,6);
}
function crown(type) {
    const close = type === 11, small = type === 6, bare = type === 7, lobed = type === 4 || close;
    const centre = [random(-63,43),920];
    const count = close ? 4 : 6;
    const k = mix(-94,68,random());
    stroke(base,centre,bare ? 26 : 19,112,144,2,k,16);
    const limbs=[];
    for (const s of signs) for(let i=0;i<count;++i) {
        const t=.073+.76*(i+random(.07,.65))/count;
        const p=at(base,bend(base,centre,k),centre,t);
        const dx=s*random(286,460)*(1.11-.57*t);
        const q=move(p,dx,random(57,210));
        limbs.push([p,q,t,s*46]);
        stroke(p,q,18*(1-.4*t),123,142,1,s*46,6);
    }
    limbs.push([at(base,bend(base,centre,k),centre,.62),centre,1,0]);
    for(const [p,q,t,arm] of limbs){
        const direction=angle(p,q), altitude=t*28;
        const n=close ? 3 : bare ? 4 : 5;
        for(let i=0;i<n;++i) {
            const u=(i+random(.27, .7))/n;
            const s=i%2 ? 1 : -1;
            const join=at(p,bend(p,q,arm),q,u), side=direction+s*random(.54,1.33);
            const b=step(join,side,random(89,179));
            const fork=random(-12,12);
            stroke(join,b,9,124,166,1,fork,5);
            if (bare) {
                for(const sign of signs){
                    const root=at(join,bend(join,b,fork),b,random(.31,.82));
                    const end=step(root,side+sign*random(.31,.81),random(56,108));
                    stroke(root,end,6,147,197,.55,sign*17,5);
                    stroke(root,end,2.5,224,241,.4,sign*18,4);
                    lance(end,side,random(17,36),11,188,4);
                }
                stroke(move(join,0,3),move(b,0,3),7,221,242,.2,fork,5,feather);
                continue;
            }
            const groups=close ? 1 : small ? 4 : 3;
            for (let j=0;j<groups;++j) {
                const tip=at(join,bend(join,b,fork),b,(j+1)/groups);
                const value=random(159,202)+altitude+5*j;
                if(small) {
                    const r=side+random(-1,1);
                    for(let z=0;z<7;++z) {
                        const st=step(tip,r,z*14);
                        lance(st,r+(z%2 ? .9 : -.9),random(53,78),random(21,39),value,4,4);
                    }
                } else {
                    const d=close ? 179 : random(76,138);
                    const a=side+random(-.96,.96);
                    leaf(tip,a,d,d*(lobed ? 1.13 : .74),value,lobed);
                    if (!close) leaf(tip,a+1.87,d*.77,d*.61,value-13,false);
                }
            }
        }
    }
    if(!bare)for(let i=0;i<(close?5:22);++i){
        const t=(i+.5)/(close?5:22), p=at(base,bend(base,centre,k),centre,t);
        leaf(p,random(-1.38,1.38),random(116,197),random(83,157),random(191,213)+17*t,lobed);
    }
}

function frond(type) {
    const palm = type === 8, fern = type === 9;
    const end = [random(-48,26),951], arc = random(-58,62);
    const stem = t => at(base,bend(base,end,arc),end,t);
    const count = palm ? 22 : fern ? 14 : 10;
    for (const s of signs) for(let i=0;i<count;++i) {
        const t=.067+.884*(i+random(.0,.48))/count;
        const root=stem(t), value=random(166,206)+t*22;
        const length=510*(.58+.46*sin(PI*t**.63))*(1-.68*t*t)*random(.82,1.08);
        const rot=s*(1.36-.52*t+random(-.12,.12));
        const tip=step(root,rot,length);
        if(palm){
            const slope=s*random(-26,57);
            if (i%5===1) continue;
            stroke(root,tip,random(47,74),value-33,value+34,.2,slope,12,blade,21);
            if (i%4===2) lance(root,rot+s*.11,length*.95,28,value+12,slope,9);
            stroke(root,tip,3.3,value+13,value+45,.27,slope,12);
        } else if(fern) {
            stroke(root,tip,7,value-21,value+21,1);
            const num=max(4,floor(length/26));
            for(let j=1;j<num;++j) for(const direction of signs){
                const p=point(root,tip,(j+random(-.3,.25))/num);
                const extent=random(55,91)*(1.12-.69*j/num);
                lance(p,rot+direction*1.15,extent,31*(1-.33*j/num),
                    value+random(-24,16),random(-11,12));
            }
            lance(point(root,tip,.8),rot,length*.27,27,value+9,4);
        } else {
            const n=7;
            stroke(root,tip,13,value-51,value-8,2);
            for(let j=0;j<n;++j) {
                const p=point(root,tip,(j+.26)/n);
                const h=random(111,189)*(1-.33*j/n);
                lance(p,rot+(j%2 ? .92 : -.91),h,h*.49,value+random(-14,18),22);
            }
        }
    }
    stroke(base,end,palm?23:16,144,239,.76,arc,26);
    lance(stem(.86),.08,165,32,218,9);
}
function grass(type) {
    const alpine=type===13, flowers=type===14;
    const wind=alpine?-110:63;
    for (let i=0;i<(flowers ? 48:68);++i) {
        const x=random(-265,265), h=random(.46,1);
        const stem=[x,random(-7,12)];
        const offset=x*.53+wind+random(-135,111);
        const end=[x+offset,852*h*(1-abs(x)/800)];
        const k=wind*.4-offset*.32+random(-95,102);
        const tone=random(alpine?177:143,201);
        stroke(stem,end,random(16,48)*(1.2-h*.49),tone-43,tone+46,.25,k,11,blade,13);
        if (alpine && i%4===1) {
            const r=Math.atan2(offset-k,end[1]);
            let q=end;
            for(let j=0;j<7;++j){
                lance(q,r+(j%2 ? .53 : -.41),random(43,64),23,221,6);
                q=step(q,r,17);
            }
        }
    }
    if(flowers) for(let i=0;i<18;++i) {
        const start=[random(-219,229),0], head=move(start,random(-163,176),random(420,931));
        stroke(start,head,9,134,186,5,0,5);
        for(let k=0;k<5;++k)
            lance(point(start,head,(k+1)/7),random(.42,.97)*(k%2?1:-1),random(72,151),46,189,8);
        const rot=random(-.5,.5);
        const r=random(40,72);
        for(let k=0;k<8;++k)
            stroke(head,step(head,rot+PI*k/4,r),r*.59,190,244,1,6,5,feather);
        for(let k=0;k<5;++k)
            stroke(head,step(head,rot+PI*k/2.5,r*.39),r*.26,163,219,1,-4,5,feather);
    }
}
function bramble() {
    for(let i=0;i<9;++i) {
        const p=[random(-160,161),0], b=move(p,random(-260,241),random(530,892));
        const arc=random(-115,137), k=bend(p,b,arc);
        stroke(p,b,17,125,159,1,arc,14);
        for(let j=0;j<8;++j) {
            const root=at(p,k,b,(j+1)/8), theta=(j%2?1:-1)*random(.57,1.76);
            const end=step(root,theta,random(35,98));
            stroke(root,end,7,142,179,2);
            for(let n=-1;n<=1;++n) {
                const sizeOfLeaf=random(76,169);
                leaf(end,theta+n*.96,sizeOfLeaf,sizeOfLeaf*.74,random(153,202)+j*4,false);
            }
        }
    }
}
const names=['fir','hemlock','spruce','snow-laden fir',
             'maple','birch','acacia','winter twig',
             'palm','fern','sage','maple spray',
             'meadow grass','seed heads','wildflowers','bramble'];
const file=Buffer.alloc(18+4*size*size);
file[2]=2; // uncompressed true colour
file.writeUInt16LE(size,12); file.writeUInt16LE(size,14);
file[16]=32; file[17]=0x28; // BGRA, origin at top left
for (let i=0;i<names.length;++i) {
    seed=0x3215b8ad ^ Math.imul(i+1,0xe382d617);
    if(i<4) conifer(i);
    else if(i<8 || i===11) crown(i);
    else if(i<11) frond(i);
    else if(i<15) grass(i);
    else bramble();
    rasterize(i,file);
}
fs.mkdirSync(path.dirname(target),{recursive:true});
fs.writeFileSync(target,file);
console.log(target);
