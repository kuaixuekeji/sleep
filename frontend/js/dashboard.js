const FEEDBACK = {
    excellent: {
        faceCls: 'face-excellent', tierLabel: '优秀', stars: 5,
        message: '昨晚睡眠质量非常棒！深睡比例充足，整体节律稳定，有助于身体恢复与记忆巩固。',
        suggestion: '继续保持规律作息，睡前可适当进行放松训练。'
    },
    good: {
        faceCls: 'face-good', tierLabel: '良好', stars: 4,
        message: '整体睡眠状态良好，作息稳定，仅轻微夜间异动，睡眠完整性较好。',
        suggestion: '可适当提前入睡时间，减少翻身异动，提升深睡时长。'
    },
    average: {
        faceCls: 'face-average', tierLabel: '一般', stars: 3,
        message: '睡眠质量一般，深睡时长不足、夜间清醒次数偏多，睡眠深度不够。',
        suggestion: '睡前1小时远离电子设备，可延长助眠音乐播放时长，减少环境干扰。'
    },
    poor: {
        faceCls: 'face-poor', tierLabel: '较差', stars: 2,
        message: '睡眠质量较差，睡眠时长不足、频繁异动清醒，休息不充分。',
        suggestion: '调整作息时间，固定入睡时段，排查枕头、环境光线等干扰因素，必要时增加午休补充精力。'
    },
    none: {
        faceCls: 'face-none', tierLabel: '暂无数据', stars: 0,
        message: '今日暂无睡眠数据，设备未监测到睡眠记录。',
        suggestion: '请确保设备已放置在枕头下方并开启监测。'
    }
};

const dashboard = {
    async init() {
        // Logout button
        document.getElementById('btn-logout-dash').addEventListener('click', () => app.logout());

        // Sidebar navigation
        document.querySelectorAll('.side .nav-item').forEach(item => {
            item.addEventListener('click', function() {
                document.querySelectorAll('.side .nav-item').forEach(n => n.classList.remove('on'));
                this.classList.add('on');
                dashboard.showPanel(this.dataset.nav);
            });
        });

        // Load today data
        const todayResult = await api.fetchToday();
        if (todayResult.unauthorized) {
            app.showView('login');
            return;
        }
        this.renderMetrics(todayResult.data);

        // Load 7 day data
        const weekResult = await api.fetch7Days();
        if (!weekResult.unauthorized && weekResult.data && weekResult.data.length > 0) {
            charts.destroy();
            charts.buildDurationChart(weekResult.data);
            charts.buildRatioChart(weekResult.data);
        } else {
            document.getElementById('charts-row').innerHTML = `
                <div class="card"><h4>近7天睡眠趋势</h4><div class="empty-state">暂无历史数据</div></div>
                <div class="card"><h4>深睡与浅睡时长</h4><div class="empty-state">暂无历史数据</div></div>`;
        }

        // Calendar
        await calendar.init();

        // Render feedback
        this.renderFeedback(todayResult.data);
    },

    renderMetrics(data) {
        if (!data) {
            document.getElementById('today-metrics').innerHTML = `
                <div class="metric" style="grid-column:1/-1;text-align:center;padding:24px;">
                    <span>暂无今日数据</span>
                </div>`;
            return;
        }

        const hm = (m) => `${Math.floor(m/60)}h${m%60}m`;

        document.getElementById('today-metrics').innerHTML = `
            <div class="metric"><span>入睡时间</span><b>${data.sleep_time} 🌙</b></div>
            <div class="metric"><span>起床时间</span><b>${data.wake_time} ☀️</b></div>
            <div class="metric"><span>总睡眠时长</span><b>${hm(data.total_duration_minutes)}</b></div>
            <div class="metric"><span>深睡时长</span><b>${hm(data.deep_duration_minutes)}</b></div>
            <div class="metric"><span>浅睡时长</span><b>${hm(data.light_duration_minutes)}</b></div>
            <div class="metric"><span>清醒次数</span><b>${data.movement_count}次</b></div>
            <div class="metric score"><span>睡眠评分</span><b>${data.score}分 ⭐</b></div>`;
    },

    renderFeedback(data) {
        const tier = data ? (data.score_tier || scoreToTier(data.score)) : 'none';
        const fb = FEEDBACK[tier] || FEEDBACK.none;
        const starsHtml = fb.stars > 0 ? '★'.repeat(fb.stars) + '☆'.repeat(5 - fb.stars) : '☆☆☆☆☆';

        document.getElementById('feedback-area').innerHTML = `
            <div class="feedback-inner">
                <div class="face ${fb.faceCls}"></div>
                <div>
                    <h4>${fb.tierLabel}</h4>
                    <div class="rating">${starsHtml}</div>
                    <p>${fb.message}</p>
                    <p class="suggestion"><b>改善建议：</b>${fb.suggestion}</p>
                </div>
            </div>`;
    },

    showPanel(panel) {
        // Panel switching placeholder — all core data stays visible
        // Future: switch main content area for history/device/settings panels
        switch (panel) {
            case 'dashboard':
                document.querySelector('.section-title').textContent = '今日睡眠概览';
                break;
            case 'history':
                document.querySelector('.section-title').textContent = '历史睡眠记录';
                break;
            case 'feedback':
                document.querySelector('.section-title').textContent = '智能睡眠反馈';
                break;
            case 'device':
                document.querySelector('.section-title').textContent = '设备管理';
                break;
            case 'scene':
                document.querySelector('.section-title').textContent = '场景联动';
                break;
            case 'settings':
                document.querySelector('.section-title').textContent = '设置中心';
                break;
        }
    }
};

function scoreToTier(score) {
    if (score >= 85) return 'excellent';
    if (score >= 70) return 'good';
    if (score >= 60) return 'average';
    return 'poor';
}
