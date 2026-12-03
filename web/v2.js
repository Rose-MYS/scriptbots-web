'use strict';

let tool = 'select', hoverPoint = null, following = false, lostId = -1;
let familyStamp = '', jump = null, feedbackTimer;
const names = new Map();
const displayName = id => names.get(id) ? names.get(id)+' #'+id : '#'+id;
const isBrush = () => tool === 'food' || tool === 'clear';
const radius = () => Number(el('radius').value);

function feedback(text) {
    const box = el('feedback');
    box.textContent = text;
    box.hidden = false;
    clearTimeout(feedbackTimer);
    feedbackTimer = setTimeout(() => { box.hidden = true; },2300);
}

function setTool(value) {
    tool = value;
    for (const b of el('tools').querySelectorAll('[data-tool]'))
        b.setAttribute('aria-pressed',b.dataset.tool === value);
    el('brush').hidden = !isBrush();
    hoverPoint = null;
}

function drawBrush() {
    if (!isBrush() || !hoverPoint) return;
    ctx.beginPath();
    ctx.arc(hoverPoint.x,hoverPoint.y,radius(),0,Math.PI*2);
    ctx.fillStyle = tool === 'clear' ? '#eb94792b' : '#a2ddbd2b';
    ctx.strokeStyle = tool === 'clear' ? '#ffb29c' : '#a9eec8';
    ctx.lineWidth = 1.5/frameScale;
    ctx.fill(); ctx.stroke();
}

function applyTool(p) {
    if (p.x < 0 || p.y < 0 || p.x >= geometry.width || p.y >= geometry.height) return;
    if (tool === 'food') {
        engine._sb_add_food(p.x,p.y,radius());
        feedback('已撒下食物');
    } else if (tool === 'clear') {
        const n = engine._sb_clear_area(p.x,p.y,radius());
        feedback('已清空圈内食物，移除 '+n+' 只虫子');
    } else {
        const carn = tool === 'carn';
        const id = engine._sb_add_agent(p.x,p.y,carn ? 1 : 0);
        feedback('放下'+(carn ? '肉食者' : '草食者')+' #'+id);
    }
    draw(); panels();
}

function setFollow(value) {
    following = value;
    el('follow').checked = value;
}

function chooseAgent(id, follow = false, center = false) {
    selected = id;
    lostId = -1;
    const a = id >= 0 ? read(engine._sb_agent_info(id)) : null;
    setFollow(Boolean(a && follow));
    if (a && center) { camera.x = a.x; camera.y = a.y; }
    el('pet-name').value = names.get(id) || '';
    familyStamp = '';
    inspect(); draw();
}

function familyButton(r, successor = false) {
    const b = document.createElement('button');
    b.textContent = successor ? '改跟它的孩子 '+displayName(r.id)
        : displayName(r.id)+' · 第'+r.generation+'代 · '+(r.death < 0 ? '存活' : '已故');
    b.title = '出生于第 '+r.birth+' 步'+(r.death < 0 ? '' : '，离世于第 '+r.death+' 步');
    b.onclick = () => chooseAgent(r.id,successor || following,true);
    return b;
}

function updateFamily(info) {
    const family = selected >= 0 ? read(engine._sb_lineage(selected)) : null;
    if (!info && following) {
        lostId = selected;
        setFollow(false);
        feedback(displayName(selected)+' 已离世');
    }
    el('breed').disabled = !info;
    el('follow').disabled = !info;
    el('family').hidden = selected < 0;
    const stamp = JSON.stringify([family,lostId,names.get(selected)]);
    if (stamp === familyStamp) return;
    familyStamp = stamp;
    const rows = el('relatives'), choices = el('successors');
    rows.replaceChildren(); choices.replaceChildren();
    el('loss').hidden = lostId < 0;
    if (selected < 0) return;
    const living = family ? family.children.filter(c => c.death < 0) : [];
    if (lostId >= 0) {
        el('loss').textContent = displayName(selected)+' 已离世。'+(living.length ? '可以继续跟随它的孩子。' : '目前没有存活的直接孩子。');
        for (const c of living) choices.append(familyButton(c,true));
    }
    if (!family) { rows.textContent = '这只虫子的档案已超过保留期限。'; return; }
    for (const [label,records] of [['祖先',[...family.ancestors].reverse()],['自己',[family.self]],['孩子',family.children]]) {
        const row = document.createElement('div'), title = document.createElement('span');
        row.className = 'family-row';
        title.textContent = label;
        row.append(title);
        if (!records.length) row.append(label === '祖先' && family.self.parentid >= 0 ? '档案已过期' : '无');
        for (const r of records) row.append(familyButton(r));
        rows.append(row);
    }
}

const comparisonMetrics = {
    herb:'草食数量',carn:'肉食数量',herbivore:'平均草食度',highest:'最高代数',speed:'平均速度（距离 / 步）',
    temperature:'平均温度偏好',smell:'嗅觉系数',sound:'移动声感知',hearing:'听觉系数',vision:'视觉系数',
    blood:'血味感知',activity:'大脑平均活跃度'
};

function showComparison(before,after,cancelled) {
    el('comparison-title').textContent = cancelled ? '快进已取消' : '快进前后';
    el('compare-range').textContent = '第 '+before.step.toLocaleString()+' 步 → 第 '+after.step.toLocaleString()+' 步';
    const body = el('compare-values');
    body.replaceChildren();
    for (const [key,label] of Object.entries(comparisonMetrics)) {
        const a = before[key], b = after[key], row = document.createElement('tr');
        const decimals = ['herb','carn','highest'].includes(key) ? 0 : 4;
        const change = b > a ? '↑' : b < a ? '↓' : '—';
        const title = document.createElement('th');
        title.scope = 'row'; title.textContent = label; row.append(title);
        for (const text of [a.toFixed(decimals),b.toFixed(decimals),change]) {
            const cell = document.createElement('td'); cell.textContent = text; row.append(cell);
        }
        row.lastChild.className = b > a ? 'rise' : b < a ? 'fall' : '';
        body.append(row);
    }
    el('comparison').showModal();
}

function lockJump(active) {
    for (const selector of ['.controls','#tools','#fit','#family','#world','#jumps'])
        document.querySelector(selector).inert = active;
    el('jumps').hidden = active;
    el('progress-row').hidden = !active;
}
function startJump(n) {
    if (jump) return;
    running = false; el('fast').checked = false; status();
    jump = {before:read(engine._sb_stats()),total:n,done:0};
    el('progress').max = n; el('progress').value = 0;
    el('progress-label').textContent = '0 / '+n;
    el('status').textContent = '快进中';
    lockJump(true); el('cancel').focus();
}
function finishJump(cancelled) {
    if (!jump) return;
    const before = jump.before, after = read(engine._sb_stats());
    jump = null;
    lockJump(false); status(); draw(); panels();
    showComparison(before,after,cancelled);
}
function advanceJump() {
    const limit = performance.now()+12;
    do {
        const n = Math.min(4,jump.total-jump.done);
        advance(n); jump.done += n;
    } while (jump.done < jump.total && performance.now() < limit);
    el('progress').value = jump.done;
    el('progress-label').textContent = jump.done.toLocaleString()+' / '+jump.total.toLocaleString();
    if (jump.done === jump.total) finishJump(false);
}

function resetV2() {
    names.clear(); setFollow(false); lostId = -1; familyStamp = '';
    el('pet-name').value = ''; el('feedback').hidden = true;
    const range = el('radius');
    range.min = geometry.cell; range.max = geometry.height/3; range.step = geometry.cell;
    range.value = geometry.cell*4; el('radius-value').textContent = range.value;
    setTool('select');
}
function controlsV2() {
    for (const b of el('tools').querySelectorAll('[data-tool]'))
        b.onclick = () => { setTool(b.dataset.tool); el('fast').checked = false; status(); draw(); };
    el('radius').oninput = () => { el('radius-value').textContent = radius(); draw(); };
    el('breed').onclick = () => {
        feedback(engine._sb_force_reproduce(selected) ? displayName(selected)+' 生了一窝' : '这只虫子已离世');
        draw(); panels();
    };
    el('pet-name').oninput = e => { names.set(selected,e.target.value.trim()); inspect(); };
    el('follow').onchange = e => { setFollow(e.target.checked); draw(); };
    for (const b of el('jumps').querySelectorAll('button'))
        b.onclick = () => startJump(Number(b.dataset.jump));
    el('cancel').onclick = () => finishJump(true);
}
