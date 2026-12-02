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
    let epoch, count, agents;
    const m = await createWorld({
        wasmBinary: fs.readFileSync(path.join(__dirname, '../web/scriptbots.wasm')),
        sbBeginFrame(e, n) { epoch = e; count = n; agents = []; },
        sbFood() {},
        sbAgent(id, x, y, angle, r, g, b, health, spike, herbivore) {
            agents.push([id, x, y, angle, health, spike, herbivore]);
        },
        sbEndFrame() { assert.equal(agents.length, count); }
    });
    const json = ptr => JSON.parse(m.UTF8ToString(ptr));
    for (const seed of [1, 2, 3]) {
        const native = execFileSync(process.argv[2], [seed, 2000, 1], {encoding: 'utf8'}).trimEnd().split('\n');
        assert.equal(native.length, 2001);
        m._sb_init(seed);
        for (let step = 1; step <= 2000; ++step) {
            m._sb_step(1);
            m._sb_draw(0);
            let x = 0, y = 0, health = 0;
            for (const a of agents) { x += a[1]; y += a[2]; health += a[4]; }
            const c = json(m._sb_counts());
            const line = `step=${step} epoch=${epoch} agents=${count} herb=${c.herb} carn=${c.carn} x=${fixed6(x)} y=${fixed6(y)} health=${fixed6(health)}`;
            assert.equal(line, native[step - 1], `seed ${seed}, step ${step}\nwasm: ${line}\nlinux: ${native[step - 1]}`);
        }
        const digest = checksum(agents, id => json(m._sb_agent_info(id)));
        assert.equal('checksum=' + digest, native[2000]);
        console.log(`PASS wasm/linux seed=${seed} steps=2000 matched=2001 checksum=${digest}`);
    }
}
main().catch(error => { console.error(error); process.exitCode = 1; });
