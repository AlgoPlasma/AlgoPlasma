// SPDX-License-Identifier: GPL-3.0-only
// The formulas and two small example graphs are local so the lessons also work offline.
(function () {
    "use strict";
    const blue = "#176189";
    const orange = "#ab481c";
    const ink = "#173550";
    const axis = "#708b9f";

    function element(tag, parent, text) {
        const node = document.createElement(tag);
        if (text !== undefined) node.textContent = text;
        parent.append(node);
        return node;
    }

    function lesson(node) {
        const zh = node.closest(".ap-lang-zh");
        const tr = (cn, en) => zh ? cn : en;
        node.replaceChildren();
        node.classList.add("m02-interactive");
        const controls = element("div", node);
        controls.className = "m02-controls";
        const plot = element("div", node);
        const output = element("output", node);
        output.setAttribute("aria-live", "polite");

        function slider(name, min, max, step, start) {
            const label = element("label", controls, name);
            const input = element("input", label);
            Object.assign(input, {type: "range", min, max, step, value: start});
            return input;
        }

        function buttons(names, select) {
            const items = names.map((name, index) => {
                const button = element("button", controls, name);
                button.type = "button";
                button.addEventListener("click", () => select(index));
                return button;
            });
            return index => items.forEach((item, i) => item.setAttribute("aria-pressed", i === index));
        }

        // Coordinates and text below come only from fixed examples and numeric range controls.
        function draw(width, height, title, paths) {
            plot.innerHTML = `<svg viewBox="0 0 ${width} ${height}" role="img" aria-label="${title}">
                <g text-anchor="middle" fill="${ink}" font-size="16" stroke-linecap="round">${paths}</g></svg>`;
        }
        return {tr, slider, buttons, output, draw, plot};
    }

    function label(x, y, text, color = ink) {
        return `<text x="${x}" y="${y}" fill="${color}">${text}</text>`;
    }

    function octant({tr, slider, draw, output}) {
        const radius = slider(tr("半径 R (m)", "Radius R (m)"), 0.1, 0.95, 0.01, 0.5);
        function update() {
            const r = radius.valueAsNumber;
            const a = Math.PI * r * r / 2;
            const v = a * r / 3;
            const pixels = 180 * r;
            draw(535, 231, tr("球心截面和球面片读数", "Central section and octant measures"), `
                <rect x="51" y="16" width="180" height="180" fill="#f8e7d1"/>
                <path d="M51 196v-${pixels}a${pixels} ${pixels} 0 0 1 ${pixels} ${pixels}Z" fill="#c7e8f7"/>
                <path d="M51 ${196-pixels}a${pixels} ${pixels} 0 0 1 ${pixels} ${pixels}"
                      stroke="#007762" fill="none" stroke-width="3"/>
                <rect x="51" y="16" width="180" height="180" stroke="${axis}" fill="none"/>
                ${label(36, 212, "0")}${label(231, 215, "1")}${label(35, 24, "1")}
                ${label(140, 222, "x (m)")}${label(23, 116, "y (m)")}
                ${label(383, 43, "z = 0     ·     R = " + r.toFixed(2) + " m")}
                ${label(383, 86, "V = " + v.toFixed(6) + " m³", blue)}
                ${label(383, 121, "A (EB) = " + a.toFixed(6) + " m²", "#007762")}
                <path d="M274 145H491" stroke="#c3d4dd"/>
                ${label(383, 176, "2 fragments   ·   10 faces")}
                ${label(383, 202, "11 incidences")}`);
            output.textContent = tr("半径", "Radius") + ` ${r.toFixed(2)} m  ·  ` +
                tr("体积", "Volume") + ` ${v.toFixed(6)} m³  ·  ` +
                tr("球面片面积", "Curved area") + ` ${a.toFixed(6)} m²`;
        }
        radius.addEventListener("input", update);
        update();
    }

    function exponent(p) {
        return String(p).replace(/[0-9]/g, digit => "⁰¹²³⁴⁵⁶⁷⁸⁹"[digit]);
    }

    function power({tr, slider, draw, output}) {
        const degree = slider(tr("次数 p", "Degree p"), 0, 8, 1, 1);
        const center = slider(tr("中心 c (m)", "Center c (m)"), 0, 1, 0.01, 0.5);
        function update() {
            const c = center.valueAsNumber;
            const p = degree.valueAsNumber;
            const integral = ((1 - c) ** (p + 1) - (-c) ** (p + 1)) / (p + 1);
            const peak = Math.max(c, 1 - c) ** p;
            const negative = (p % 2) === 1;
            const zero = negative ? 127 : 209;
            const scale = (zero - 45) / peak;
            const x = u => 88 + u * 414;
            const y = u => zero - scale * (u - c) ** p;
            function shade(lo, hi, color) {
                if (hi <= lo) return "";
                const points = Array.from({length: 81}, (_, i) => {
                    const u = lo + (hi - lo) * i / 80;
                    return x(u).toFixed(2) + "," + y(u).toFixed(2);
                }).join(" ");
                return `<polygon points="${x(lo)},${zero} ${points} ${x(hi)},${zero}" fill="${color}" opacity=".18"/>
                    <polyline points="${points}" stroke="${color}" stroke-width="2.8" fill="none"/>`;
            }
            const unit = p === 0 ? "1" : `m${exponent(p)}`;
            draw(540, 258, tr("移动中心后的单项式", "Monomial about a movable center"), `
                ${label(280, 21, `(x − c)${exponent(p)}  (${unit})     ·     c = ${c.toFixed(2)} m`)}
                <path d="M88 45H502 M88 209H502" stroke="#c3d4dd" stroke-dasharray="5 4"/>
                ${shade(0, c, negative ? orange : blue)}${shade(c, 1, blue)}
                <path d="M88 38V217 M88 ${zero}H509" stroke="${axis}" stroke-width="1.5"/>
                <path d="M${x(c)} 38V217" stroke="${ink}" stroke-width="1.6" stroke-dasharray="4 4"/>
                ${label(45, 50, Number(peak.toPrecision(3)))}
                ${negative ? label(45, 214, -Number(peak.toPrecision(3))) : ""}
                ${label(45, zero + 5, "0")}
                ${label(88, 241, "0")}${label(295, 241, "x (m)")}${label(502, 241, "1")}`);
            output.textContent = `p = ${p}  ·  c = ${c.toFixed(2)} m  ·  ` +
                tr("体矩", "Volume moment") + ` = ${Number(integral.toPrecision(8))} m${exponent(3+p)}`;
        }
        degree.addEventListener("input", update);
        center.addEventListener("input", update);
        update();
    }

    // four_materials_example, internal faces only. Each triple is [face ID, body ID, body ID].
    function graph({tr, buttons, draw, output, plot}) {
        const names = ["A0", "B1", "B2", "C3", "D4", "A5", "B6", "C7", "D8"];
        const openings = [[12,0,5], [13,1,6], [14,2,6], [15,3,7], [16,4,8]];
        const interfaces = [[0,0,1], [1,0,2], [2,3,4], [3,5,6], [4,7,8],
            [5,0,3], [6,1,4], [7,2,4], [8,5,7], [9,6,8]];
        const x = i => i < 5 ? 155 : 393;
        const y = i => [52, 111, 170, 229, 288, 52, 141, 229, 288][i];
        const mark = buttons(names, select);
        function select(id) {
            mark(id);
            const neighbors = new Map();
            let paths = label(155, 20, "Cell 0") + label(393, 20, "Cell 1");
            function connect(faces, open) {
                const list = [];
                faces.forEach(([key, a, b]) => {
                    if (a !== id && b !== id) return;
                    const other = id === a ? b : a;
                    const color = open ? blue : orange;
                    neighbors.set(other, color);
                    list.push(key + " → " + names[other]);
                    const mid = (y(a) + y(b)) / 2;
                    if (open) {
                        paths += `<path d="M${x(a)} ${y(a)}L${x(b)} ${y(b)}" stroke="${blue}" stroke-width="3"/>`
                            + label(274, mid - 9, key, blue);
                    } else {
                        const sign = id < 5 ? -1 : 1;
                        const bend = x(id) + sign * (58 + Math.abs(a - b) * 25);
                        const end = x(id) + sign * 31;
                        const dy = Math.sign(y(other) - y(id));
                        const cy = y(other);
                        const start = y(id) + dy * (4 - 3 * Math.abs(a - b));
                        const mark = x(id) + sign * 51;
                        paths += `<path d="M${end} ${start}H${bend - sign*12}q${sign*12} 0 ${sign*12} ${dy*12}
                            V${cy - dy*12}q0 ${dy*12} ${-sign*12} ${dy*12}H${end}"
                            fill="none" stroke="${orange}" stroke-width="2" stroke-dasharray="5 5"/>
                            <circle cx="${mark}" cy="${cy}" r="10" fill="#f8fbfd"/>`
                            + label(mark, cy + 5, key, orange);
                    }
                });
                return list.join(",  ");
            }
            const open = connect(openings, true);
            const eb = connect(interfaces, false);
            names.forEach((name, i) => {
                const color = id === i ? ink : neighbors.get(i) || "#8195a5";
                paths += `<g data-body="${i}" style="cursor:pointer">
                    <rect x="${x(i)-31}" y="${y(i)-18}" rx="8" width="62" height="36"
                        fill="${id === i ? ink : "white"}" stroke="${color}" stroke-width="2"/>
                    ${label(x(i), y(i)+6, name, id === i ? "white" : color)}</g>`;
            });
            draw(548, 322, tr("两个格子之间的开口和格内界面", "Openings and EB faces in two cells"), paths);
            output.textContent = names[id] + "   ·   " + tr("开口 ", "Openings ") + open + "   ·   EB " + eb;
        }
        plot.addEventListener("click", event => {
            const body = event.target.closest("[data-body]");
            if (body) select(Number(body.dataset.body));
        });
        select(6);
    }

    // hall_levels_example. Counts by level for the three MG fragments.
    function levels({tr, buttons, output, plot}) {
        const rows = [[12, 0, 0], [8, 8, 8], [32, 32, 32]];
        const mark = buttons(["ML0", "ML1", "ML2", "MG"], select);
        const table = element("table", plot);
        table.setAttribute("aria-label", tr("按层和材料体统计来源格数", "Source cells by level and fragment"));
        const heading = table.createTHead().insertRow();
        for (const title of [tr("来源格", "Cells"), tr("等离子体", "Plasma"),
            tr("内壁", "Inner wall"), tr("外壁", "Outer wall")]) {
            element("th", heading, title).scope = "col";
        }
        const body = table.createTBody();
        rows.forEach((row, i) => {
            const line = body.insertRow();
            const count = row.reduce((sum, n) => sum + n, 0);
            element("th", line, `ML${i} · ${count}`).scope = "row";
            row.forEach(n => { line.insertCell().textContent = n; });
        });
        const summary = table.createTFoot().insertRow();
        const total = element("th", summary);
        total.scope = "row";
        const values = rows[0].map(() => summary.insertCell());
        function select(selected) {
            mark(selected);
            const mg = selected === 3;
            const totals = [0, 0, 0];
            rows.forEach((row, i) => {
                const active = mg || selected === i;
                body.rows[i].classList.toggle("is-active", active);
                if (active) row.forEach((n, j) => { totals[j] += n; });
            });
            total.textContent = mg ? tr("MG 合计", "MG total") : tr("选中层", "Selected");
            values.forEach((value, i) => { value.textContent = totals[i]; });
            output.textContent = (mg ? tr("MG 来源共 132 格", "132 MG source cells") : "ML" + selected) + "  ·  " +
                tr("等离子体 ", "Plasma ") + totals[0] + tr(" 格，内壁 ", ", inner wall ") + totals[1] +
                tr(" 格，外壁 ", ", outer wall ") + totals[2] + tr(" 格", " cells");
        }
        select(3);
    }

    for (const [name, init] of Object.entries({octant, power, graph, level: levels})) {
        document.querySelectorAll(".m02-" + name + "-lab").forEach(node => init(lesson(node)));
    }
})();

/* 2026-12-27 15:54 +0800 | Kunpeng Zhong | create (Codex-assisted) */
