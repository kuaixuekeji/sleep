let calYear, calMonth, calViewMode = 'month';

const SCORE_COLORS = {
    excellent: '#97d99a', // good green
    good: '#c9efcf',      // ok mint
    average: '#ffe08a',   // mid yellow
    poor: '#ffb2b2'       // bad red
};

const SCORE_CLASSES = {
    excellent: 'good',
    good: 'ok',
    average: 'mid',
    poor: 'bad'
};

const calendar = {
    async init(year, month) {
        calYear = year || new Date().getFullYear();
        calMonth = month || (new Date().getMonth() + 1);
        calViewMode = 'month';
        await this.render();
    },

    async render() {
        if (calViewMode === 'month') {
            await this.renderMonth();
        } else {
            await this.renderYear();
        }
    },

    async renderMonth() {
        const container = document.getElementById('calendar-container');
        const today = new Date();
        const todayStr = `${today.getFullYear()}-${String(today.getMonth()+1).padStart(2,'0')}-${String(today.getDate()).padStart(2,'0')}`;

        const result = await api.fetchMonth(calYear, calMonth);
        const dataByDate = {};
        if (result.success && result.data) {
            result.data.forEach(d => { dataByDate[d.date] = d; });
        }

        const firstDay = new Date(calYear, calMonth - 1, 1);
        const startDow = firstDay.getDay();
        const totalDays = new Date(calYear, calMonth, 0).getDate();

        let html = `
        <div class="cal-head">
            <div>
                <button class="cal-nav-btn" id="cal-prev">&lt; 上月</button>
                <span class="cal-month-label">${calYear}年 ${calMonth}月</span>
                <button class="cal-nav-btn" id="cal-next">下月 &gt;</button>
            </div>
            <div class="switch">
                <b id="cal-view-month">月视图</b>
                <span id="cal-view-year">年视图</span>
            </div>
        </div>
        <div class="calendar">
            <div class="dow">日</div><div class="dow">一</div><div class="dow">二</div>
            <div class="dow">三</div><div class="dow">四</div><div class="dow">五</div><div class="dow">六</div>`;

        // Empty cells before month start
        for (let i = 0; i < startDow; i++) {
            html += `<div class="day empty"></div>`;
        }

        for (let d = 1; d <= totalDays; d++) {
            const dateStr = `${calYear}-${String(calMonth).padStart(2,'0')}-${String(d).padStart(2,'0')}`;
            const record = dataByDate[dateStr];
            const isToday = dateStr === todayStr;

            let cls = '';
            if (!record) {
                cls = isToday ? 'today' : '';
                html += `<div class="day ${cls}" data-date="${dateStr}" data-score="" data-duration="" data-sleep="" data-wake="">${d}</div>`;
            } else {
                const tier = record.score_tier || scoreToTier(record.score);
                const colorCls = SCORE_CLASSES[tier] || '';
                cls = colorCls + (isToday ? ' today' : '');
                html += `<div class="day ${cls}"
                    data-date="${dateStr}"
                    data-score="${record.score}"
                    data-duration="${record.total_duration_minutes}"
                    data-sleep="${record.sleep_time}"
                    data-wake="${record.wake_time}">${d}</div>`;
            }
        }

        html += `</div>
        <div class="legend">
            <span><i class="dot" style="background:#97d99a"></i>优秀</span>
            <span><i class="dot" style="background:#c9efcf"></i>良好</span>
            <span><i class="dot" style="background:#ffe08a"></i>一般</span>
            <span><i class="dot" style="background:#ffb2b2"></i>较差</span>
        </div>`;

        container.innerHTML = html;
        this.bindMonthEvents();
    },

    async renderYear() {
        const container = document.getElementById('calendar-container');
        let html = `
        <div class="cal-head">
            <div>
                <button class="cal-nav-btn" id="cal-prev-year">&lt; 上年</button>
                <span class="cal-month-label">${calYear}年</span>
                <button class="cal-nav-btn" id="cal-next-year">下年 &gt;</button>
            </div>
            <div class="switch">
                <span id="cal-view-month">月视图</span>
                <b id="cal-view-year">年视图</b>
            </div>
        </div>
        <div class="cal-year-grid">`;

        for (let m = 1; m <= 12; m++) {
            const result = await api.fetchMonth(calYear, m);
            const dataByDate = {};
            if (result.success && result.data) {
                result.data.forEach(d => { dataByDate[d.date] = d; });
            }

            const firstDay = new Date(calYear, m - 1, 1);
            const startDow = firstDay.getDay();
            const totalDays = new Date(calYear, m, 0).getDate();

            html += `<div class="mini-month">
                <div class="mini-name">${m}月</div>
                <div class="mini-grid">`;

            for (let i = 0; i < startDow; i++) {
                html += `<div class="mini-cell"></div>`;
            }
            for (let d = 1; d <= totalDays; d++) {
                const dateStr = `${calYear}-${String(m).padStart(2,'0')}-${String(d).padStart(2,'0')}`;
                const record = dataByDate[dateStr];
                let bg = 'transparent';
                if (record) {
                    const tier = record.score_tier || scoreToTier(record.score);
                    bg = SCORE_COLORS[tier] || '#bdbdbd';
                }
                html += `<div class="mini-cell" style="background:${bg}" title="${record ? record.date + ' ' + record.score + '分' : ''}"></div>`;
            }

            html += `</div></div>`;
        }

        html += `</div>
        <div class="legend">
            <span><i class="dot" style="background:#97d99a"></i>优秀</span>
            <span><i class="dot" style="background:#c9efcf"></i>良好</span>
            <span><i class="dot" style="background:#ffe08a"></i>一般</span>
            <span><i class="dot" style="background:#ffb2b2"></i>较差</span>
        </div>`;

        container.innerHTML = html;
        this.bindYearEvents();
    },

    bindMonthEvents() {
        document.getElementById('cal-prev').addEventListener('click', () => {
            calMonth--; if (calMonth < 1) { calMonth = 12; calYear--; }
            this.render();
        });
        document.getElementById('cal-next').addEventListener('click', () => {
            calMonth++; if (calMonth > 12) { calMonth = 1; calYear++; }
            this.render();
        });
        document.getElementById('cal-view-month').addEventListener('click', () => {
            calViewMode = 'month'; this.render();
        });
        document.getElementById('cal-view-year').addEventListener('click', () => {
            calViewMode = 'year'; this.render();
        });

        // Tooltip
        const tooltip = document.getElementById('cal-tooltip');
        document.querySelectorAll('.day:not(.empty)').forEach(cell => {
            cell.addEventListener('mouseenter', (e) => {
                const d = cell.dataset;
                if (!d.score) return;
                const h = Math.floor(d.duration / 60);
                const m = d.duration % 60;
                tooltip.innerHTML = `<strong>${d.date}</strong><br>评分: ${d.score}分<br>时长: ${h}h${m}m<br>入睡: ${d.sleep}<br>起床: ${d.wake}`;
                tooltip.classList.add('show');
            });
            cell.addEventListener('mousemove', (e) => {
                tooltip.style.left = (e.clientX + 14) + 'px';
                tooltip.style.top = (e.clientY + 14) + 'px';
            });
            cell.addEventListener('mouseleave', () => { tooltip.classList.remove('show'); });
            cell.addEventListener('click', () => {
                const d = cell.dataset;
                if (!d.score) return;
                if (window.innerWidth < 760) {
                    const h = Math.floor(d.duration / 60);
                    const m = d.duration % 60;
                    alert(`${d.date}\n评分: ${d.score}分\n时长: ${h}h${m}m\n入睡: ${d.sleep}\n起床: ${d.wake}`);
                }
            });
        });
    },

    bindYearEvents() {
        document.getElementById('cal-prev-year').addEventListener('click', () => { calYear--; this.render(); });
        document.getElementById('cal-next-year').addEventListener('click', () => { calYear++; this.render(); });
        document.getElementById('cal-view-month').addEventListener('click', () => {
            calViewMode = 'month'; this.render();
        });
        document.getElementById('cal-view-year').addEventListener('click', () => {
            calViewMode = 'year'; this.render();
        });
    }
};

function scoreToTier(score) {
    if (score >= 85) return 'excellent';
    if (score >= 70) return 'good';
    if (score >= 60) return 'average';
    return 'poor';
}
