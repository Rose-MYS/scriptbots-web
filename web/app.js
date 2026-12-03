'use strict';

const el = id => document.getElementById(id);
const field = el('world'), ctx = field.getContext('2d');
const graph = el('chart'), plot = graph.getContext('2d');
let engine, geometry, counts, selected = -1, tab = 'inputs';
let steps = 0, running = true, rateTime = 0, rateSteps = 0, lastPanel = 0;
let samples = [], visibleAgents = [], camera = {x: 0, y: 0, zoom: 1};
const sampleInterval = 20;
const sensorNames = ['眼1 距离','眼1 红','眼1 绿','眼1 蓝','地面食物','眼2 距离','眼2 红','眼2 绿','眼2 蓝',
    '移动声','气味','健康','眼3 距离','眼3 红','眼3 绿','眼3 蓝','时钟1','时钟2','听觉','血味','温差',
    '眼4 距离','眼4 红','眼4 绿','眼4 蓝'];
const motorNames = ['左轮','右轮','红色','绿色','蓝色','尖刺','加速','发声','分享'];
const attributes = {age:'年龄',generation:'代数',health:'健康',herbivore:'草食度',temperature:'温度偏好',
    vision:'视觉',smell:'嗅觉',sound:'移动声感知',hearing:'听觉',blood:'血味感知'};

const read = pointer => JSON.parse(engine.UTF8ToString(pointer));
const clamp = (v, lo, hi) => Math.min(hi, Math.max(lo, v));
function surface(canvas) {
    const ratio = window.devicePixelRatio || 1;
    const w = canvas.clientWidth, h = canvas.clientHeight;
    if (canvas.width !== Math.round(w*ratio) || canvas.height !== Math.round(h*ratio)) {
        canvas.width = Math.round(w*ratio);
        canvas.height = Math.round(h*ratio);
    }
    return {w, h, ratio};
}
function scale() {
    return camera.zoom * Math.min((field.clientWidth-16)/geometry.width, (field.clientHeight-16)/geometry.height);
}
function worldPoint(x, y) {
    return {x: camera.x + (x-field.clientWidth/2)/scale(), y: camera.y + (y-field.clientHeight/2)/scale()};
}
function fit() {
    camera = {x:geometry.width/2, y:geometry.height/2, zoom:1};
    el('zoom').textContent = '100%';
}
let frameScale = 1;
const renderer = {
    sbBeginFrame() {
        const {w,h,ratio} = surface(field);
        frameScale = scale();
        visibleAgents = [];
        ctx.setTransform(ratio,0,0,ratio,0,0);
        ctx.fillStyle = '#102737';
        ctx.fillRect(0,0,w,h);
        ctx.translate(w/2,h/2);
        ctx.scale(frameScale,frameScale);
        ctx.translate(-camera.x,-camera.y);
        ctx.save();
        ctx.beginPath();
        ctx.rect(0,0,geometry.width,geometry.height);
        ctx.clip();
        ctx.fillStyle = '#203d4b';
        ctx.fillRect(0,0,geometry.width,geometry.height);
        ctx.lineWidth = 1/frameScale;
        ctx.strokeStyle = '#2c4955';
        ctx.beginPath();
        const spacing = geometry.cell*5;
        for (let x=0; x<=geometry.width; x+=spacing) {ctx.moveTo(x,0); ctx.lineTo(x,geometry.height);}
        for (let y=0; y<=geometry.height; y+=spacing) {ctx.moveTo(0,y); ctx.lineTo(geometry.width,y);}
        ctx.stroke();
    },
    sbFood(x,y,q) {
        if (q <= 0) return;
        ctx.fillStyle = 'rgba(140,210,171,' + clamp(q,0,1) + ')';
        ctx.fillRect(x*geometry.cell,y*geometry.cell,geometry.cell,geometry.cell);
    },
    sbAgent(id,x,y,angle,r,g,b,health,spike,herbivore,isSelected) {
        const size = Math.max(geometry.radius, 2.7/frameScale);
        visibleAgents.push({id,x,y,size});
        ctx.save();
        ctx.translate(x,y);
        ctx.rotate(angle);
        ctx.lineWidth = 1/frameScale;
        ctx.strokeStyle = '#d8e9de';
        ctx.beginPath();
        ctx.moveTo(size,0);
        ctx.lineTo(size*(1.6+spike),0);
        ctx.stroke();
        ctx.beginPath();
        ctx.ellipse(0,0,size,size*.8,0,0,Math.PI*2);
        ctx.fillStyle = 'rgb(' + [r,g,b].map(c=>Math.round(255*clamp(c,0,1))).join(',') + ')';
        ctx.fill();
        ctx.stroke();
        ctx.restore();
        if (id === selected) {
            ctx.strokeStyle='#ffd087';
            ctx.lineWidth=2/frameScale;
            ctx.beginPath();
            ctx.arc(x,y,size+5/frameScale,0,Math.PI*2);
            ctx.stroke();
            ctx.fillStyle='#ffe1a6';
            ctx.font=(12/frameScale)+'px monospace';
            ctx.fillText('#'+id,x+size+8/frameScale,y-3/frameScale);
        }
    },
    sbEndFrame() { drawBrush(); ctx.restore(); }
};
function draw() {
    if (!engine || el('fast').checked || jump) return;
    if (following) {
        const a = read(engine._sb_agent_info(selected));
        if (a) { camera.x = a.x; camera.y = a.y; }
    }
    engine._sb_draw(1);
}
function chart() {
    const {w,h,ratio}=surface(graph);
    plot.setTransform(ratio,0,0,ratio,0,0);
    plot.clearRect(0,0,w,h);
    if (!samples.length) return;
    const left=40,right=w-17,top=12,bottom=h-27;
    const values=samples.flatMap(s=>[s.herb,s.carn]);
    const lo=Math.max(0,Math.floor((Math.min(...values)-2)/5)*5);
    const hi=Math.ceil((Math.max(...values)+2)/5)*5;
    const first=samples[0].step, last=Math.max(first+sampleInterval,samples.at(-1).step);
    const px=s=>left+(right-left)*(s-first)/(last-first);
    const py=v=>bottom-(bottom-top)*(v-lo)/(hi-lo);
    plot.font='11px Consolas, monospace';
    plot.fillStyle='#506a77';
    plot.lineWidth=1;
    for (const v of [lo,(lo+hi)/2,hi]) {
        plot.textAlign='right'; plot.fillText(v,left-7,py(v)+3);
        plot.strokeStyle='#d9e3e3'; plot.beginPath(); plot.moveTo(left,py(v)); plot.lineTo(right,py(v)); plot.stroke();
    }
    plot.textAlign='left'; plot.fillText(first+' 步',left,h-8);
    plot.textAlign='right'; plot.fillText(samples.at(-1).step+' 步',right,h-8);
    for (const [key,color] of [['herb','#176e71'],['carn','#b7523b']]) {
        plot.strokeStyle=color; plot.lineWidth=2; plot.beginPath();
        samples.forEach((s,i)=>i ? plot.lineTo(px(s.step),py(s[key])) : plot.moveTo(px(s.step),py(s[key])));
        plot.stroke();
        const end=samples.at(-1);
        plot.fillStyle=color; plot.beginPath(); plot.arc(px(end.step),py(end[key]),2.3,0,Math.PI*2); plot.fill();
    }
}
function sample() {
    counts=read(engine._sb_counts());
    samples.push({step:steps,herb:counts.herb,carn:counts.carn});
    if (samples.length>240) samples.shift();
}
function advance(n) {
    while (n>0) {
        const chunk=Math.min(n,sampleInterval-steps%sampleInterval);
        engine._sb_step(chunk); steps+=chunk; n-=chunk;
        if (steps%sampleInterval===0) sample();
    }
}
function inspect() {
    const info = selected < 0 ? null : read(engine._sb_agent_info(selected));
    updateFamily(info);
    el('empty').hidden=selected>=0; el('inspection').hidden=!info;
    el('agent-id').textContent=selected>=0 ? displayName(selected) : '未选中';
    if (!info) return;
    const props=el('attributes');
    if (!props.children.length) {
        for (const label of Object.values(attributes)) {
            const dt=document.createElement('dt');
            dt.textContent=label;
            props.append(dt,document.createElement('dd'));
        }
    }
    Object.keys(attributes).forEach((key,i)=>{
        props.children[i*2+1].textContent=i<2 ? info[key] : info[key].toFixed(2);
    });
    const signals=el('signals'), values=info[tab];
    const names=tab==='inputs' ? sensorNames : motorNames;
    el('inputs').setAttribute('aria-pressed',tab==='inputs');
    el('outputs').setAttribute('aria-pressed',tab==='outputs');
    if (signals.dataset.tab!==tab || signals.children.length!==values.length) {
        signals.dataset.tab=tab;
        signals.classList.toggle('out',tab==='outputs');
        signals.replaceChildren();
        values.forEach((_,i)=>{
            const row=document.createElement('div'); row.className='signal';
            const label=document.createElement('span'), index=document.createElement('small');
            index.textContent=String(i).padStart(2,'0');
            label.append(index,names[i] || '通道');
            const track=document.createElement('span'); track.className='track';
            track.append(document.createElement('i'));
            row.append(label,track,document.createElement('output')); signals.append(row);
        });
    }
    values.forEach((v,i)=>{
        const row=signals.children[i];
        row.children[1].firstChild.style.transform='scaleX('+clamp(v,0,1)+')';
        row.lastChild.textContent=v.toFixed(3);
    });
}
function panels() {
    counts=read(engine._sb_counts());
    el('herb').textContent=counts.herb; el('carn').textContent=counts.carn;
    el('ticks').textContent=String(steps);
    inspect(); chart();
}
function status() {
    el('pause').textContent=running?'暂停':'继续';
    el('status').textContent=running?(el('fast').checked?'快进中':'运行中'):'已暂停';
    el('lamp').classList.toggle('live',running);
    el('frozen').hidden=!el('fast').checked;
    rateTime=performance.now(); rateSteps=steps; el('rate').textContent='0';
}
function restart() {
    engine._sb_init(Number(el('seed').value));
    geometry=read(engine._sb_counts());
    steps=0; selected=-1; samples=[]; running=true;
    el('fast').checked=false; tab='inputs';
    el('extent').textContent=geometry.width+' × '+geometry.height;
    resetV2(); fit(); sample(); status(); draw(); panels();
}
function animate(now) {
    if (jump) advanceJump();
    else if (running) {
        const perFrame=Number(el('speed').value);
        advance(perFrame);
        if (el('fast').checked) {
            const until=now+13;
            while (performance.now()<until) advance(perFrame);
        } else draw();
    }
    if (now-lastPanel>=120) { panels(); lastPanel=now; }
    if (now-rateTime>=800) {
        el('rate').textContent=Math.round((steps-rateSteps)*1000/(now-rateTime));
        rateTime=now; rateSteps=steps;
    }
    requestAnimationFrame(animate);
}
function controls() {
    el('pause').onclick=()=>{ running=!running; status(); panels(); };
    el('step').onclick=()=>{ running=false; advance(1); status(); draw(); panels(); };
    el('fit').onclick=()=>{ el('fast').checked=false; setFollow(false); fit(); status(); draw(); };
    el('fast').onchange=()=>{ status(); draw(); };
    el('restart').onsubmit=e=>{ e.preventDefault(); restart(); };
    for (const name of ['inputs','outputs']) el(name).onclick=()=>{ tab=name; inspect(); };
    field.addEventListener('wheel',e=>{
        e.preventDefault();
        if (el('fast').checked || jump) return;
        const at=worldPoint(e.offsetX,e.offsetY);
        camera.zoom=clamp(camera.zoom*Math.exp(-e.deltaY*.0015),.5,40);
        const after=worldPoint(e.offsetX,e.offsetY);
        camera.x+=at.x-after.x; camera.y+=at.y-after.y;
        el('zoom').textContent=Math.round(camera.zoom*100)+'%'; draw();
    },{passive:false});
    let drag=null;
    field.onpointerdown=e=>{
        if (el('fast').checked || jump || drag || e.button!==0) return;
        drag={id:e.pointerId,x:e.clientX,y:e.clientY,cx:camera.x,cy:camera.y,moved:false};
        field.setPointerCapture(e.pointerId);
        if (tool === 'food') applyTool(worldPoint(e.offsetX,e.offsetY));
    };
    field.onpointermove=e=>{
        hoverPoint = worldPoint(e.offsetX,e.offsetY);
        if (!drag || drag.id!==e.pointerId) {
            if (isBrush()) draw();
            return;
        }
        const dx=e.clientX-drag.x,dy=e.clientY-drag.y;
        if (Math.hypot(dx,dy)>3) drag.moved=true;
        if (drag.moved && tool === 'select') {
            setFollow(false); camera.x=drag.cx-dx/scale(); camera.y=drag.cy-dy/scale();
        } else if (drag.moved && tool === 'food') {
            applyTool(hoverPoint);
        }
        draw();
    };
    field.onpointerleave=()=>{hoverPoint=null; if (isBrush()) draw();};
    field.onpointercancel=()=>{drag=null;};
    field.onpointerup=e=>{
        if (!drag || drag.id!==e.pointerId) return;
        if (tool !== 'select') {
            if (tool !== 'food') applyTool(worldPoint(e.offsetX,e.offsetY));
        } else if (!drag.moved) {
            let p=worldPoint(e.offsetX,e.offsetY);
            let nearest=Infinity;
            const at=p;
            for (const a of visibleAgents) {
                const d=Math.hypot(a.x-at.x,a.y-at.y);
                if (d<=a.size && d<nearest) { nearest=d; p=a; }
            }
            chooseAgent(engine._sb_select(p.x,p.y));
        }
        drag=null;
    };
    new ResizeObserver(()=>{ draw(); chart(); }).observe(field);
}
async function start() {
    try {
        engine=await createScriptBots(renderer);
        controls(); controlsV2(); restart(); requestAnimationFrame(animate);
    } catch (err) {
        el('status').textContent='载入失败，请检查本地构建与 HTTP 服务';
        console.error(err);
    }
}
start();
