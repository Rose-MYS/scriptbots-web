// Exercise the same exported module and frame callbacks as the browser.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { execFileSync } = require('node:child_process');
const createWorld = require('../web/scriptbots.js');

// printf rounds an exact halfway case to even. For six decimal places a
// binary float is exactly halfway only when its reduced denominator is 128.
function fixed6(x) {
    if (Number.isInteger(x * 128) && Math.abs(x * 128) % 2 === 1) {
        const low = Math.floor(x * 1e6);
        return ((low + (low % 2)) / 1e6).toFixed(6);
    }
    return x.toFixed(6);
}

function checksum(agents, info) {
    let hash = 14695981039346656037n;
    const bits = new DataView(new ArrayBuffer(4));
    function add(uint) {
        for (let i = 0; i < 4; ++i) {
            hash = BigInt.asUintN(64, (hash ^ BigInt(uint & 255)) * 1099511628211n);
            uint >>>= 8;
        }
    }
    for (const [id, x, y, angle, health, spike, herbivore] of agents) {
        const a = info(id);
        add(id); add(a.age); add(a.generation);
        for (const value of [x, y, health, angle, herbivore, spike, a.w1, a.w2, a.repcounter]) {
            bits.setFloat32(0, value);
            add(bits.getUint32(0));
        }
    }
    return hash.toString(16).padStart(16, '0');
}

async function main() {
    const script = path.join(__dirname,'interventions/basic.txt');
    const events = fs.readFileSync(script,'utf8').split(/\r?\n/)
        .map(s => s.split('#')[0].trim()).filter(Boolean).map(line => {
            const [step,type,...args] = line.split(/\s+/);
            return {step:Number(step),type,args:args.map(Number)};
        });
    let epoch, count, agents, scripted = false, trace;
    const bits = new DataView(new ArrayBuffer(4));
    function word(v) { trace = Math.imul(trace ^ v,16777619) >>> 0; }
    function number(v) { bits.setFloat32(0,v); word(bits.getUint32(0)); }
    const m = await createWorld({
        wasmBinary: fs.readFileSync(path.join(__dirname, '../web/scriptbots.wasm')),
        sbBeginFrame(e, n) { epoch = e; count = n; agents = []; },
        sbFood(x,y,q) { if (scripted && q !== 0) { word(x); word(y); number(q); } },
        sbAgent(id, x, y, angle, r, g, b, health, spike, herbivore) {
            if (scripted) { word(id); for (const v of [x,y,angle,health,spike,herbivore]) number(v); }
            agents.push([id, x, y, angle, health, spike, herbivore]);
        },
        sbEndFrame() { assert.equal(agents.length, count); }
    });
    const json = ptr => JSON.parse(m.UTF8ToString(ptr));
    // Check the public contracts on a living family and again after the parent dies.
    m._sb_init(42);
    const id = m._sb_add_agent(1000,1000,0);
    m._sb_step(1);
    assert.equal(m._sb_force_reproduce(id),1);
    const family = json(m._sb_lineage(id));
    assert.ok(family.children.length > 0);
    for (const child of family.children) {
        assert.equal(child.birth,1);
        assert.equal(child.death,-1);
        assert.equal(json(m._sb_agent_info(child.id)).parentid,id);
        assert.deepEqual(json(m._sb_lineage(child.id)).ancestors,[family.self]);
    }
    const parent = json(m._sb_agent_info(id));
    assert.equal(m._sb_clear_area(parent.x,parent.y,0),1);
    assert.equal(json(m._sb_lineage(id)).self.death,1);
    assert.equal(json(m._sb_lineage(family.children[0].id)).ancestors[0].death,1);
    assert.equal(m._sb_force_reproduce(id),0);
    const stats = json(m._sb_stats()), counts = json(m._sb_counts());
    assert.deepEqual([stats.step,stats.herb,stats.carn],[1,counts.herb,counts.carn]);
    assert.equal(stats.outputs.length,parent.outputs.length);
    m._sb_clear_area(parent.x,parent.y,counts.width + counts.height);
    const empty = json(m._sb_stats());
    assert.equal(empty.herb + empty.carn,0);
    assert.equal(empty.activity,0);
    const journal = json(m._sb_interventions());
    const beforeReplay = json(m._sb_lineage(id));
    m._sb_init(42);
    let replayStep = 0;
    for (const event of journal) {
        m._sb_step(event.step - replayStep);
        replayStep = event.step;
        m['_sb_' + event.type](...event.args);
    }
    assert.deepEqual(json(m._sb_stats()),empty);
    assert.deepEqual(json(m._sb_lineage(id)),beforeReplay);
    assert.deepEqual(json(m._sb_interventions()),journal);
    console.log('PASS lineage, dead parent, stats, empty world and journal replay');
    for (const withEvents of [false,true]) {
      scripted = withEvents;
      for (const seed of [1, 2, 3]) {
        trace = 2166136261;
        const native = execFileSync(process.argv[2], [seed, 2000, 1,...(scripted ? [script] : [])], {encoding: 'utf8'}).trimEnd().split(/\r?\n/);
        assert.equal(native.length, 2001);
        m._sb_init(seed);
        const apply = step => {
            if (scripted) for (const event of events) {
                if (event.step === step) m['_sb_' + event.type](...event.args);
            }
        };
        apply(0);
        for (let step = 1; step <= 2000; ++step) {
            m._sb_step(1);
            apply(step);
            m._sb_draw(scripted ? 1 : 0);
            let x = 0, y = 0, health = 0;
            for (const a of agents) { x += a[1]; y += a[2]; health += a[4]; }
            const c = json(m._sb_counts());
            let line = `step=${step} epoch=${epoch} agents=${count} herb=${c.herb} carn=${c.carn} x=${fixed6(x)} y=${fixed6(y)} health=${fixed6(health)}`;
            if (scripted) line += ' trace='+trace.toString(16).padStart(8,'0');
            assert.equal(line, native[step - 1], `seed ${seed}, step ${step}\nwasm: ${line}\nlinux: ${native[step - 1]}`);
        }
        const digest = checksum(agents, id => json(m._sb_agent_info(id)));
        assert.equal('checksum=' + digest, native[2000]);
        assert.deepEqual(json(m._sb_interventions()),scripted ? events : []);
        console.log(`PASS wasm/linux interventions=${scripted} seed=${seed} steps=2000 matched=2001 checksum=${digest}`);
      }
    }
}
main().catch(error => { console.error(error); process.exitCode = 1; });
