let durationChart = null;
let ratioChart = null;

const charts = {
    destroy() {
        if (durationChart) { durationChart.destroy(); durationChart = null; }
        if (ratioChart) { ratioChart.destroy(); ratioChart = null; }
    },

    buildDurationChart(data) {
        const ctx = document.getElementById('chart-duration').getContext('2d');
        const labels = data.map(d => d.date.slice(5));
        const totalHours = data.map(d => (d.total_duration_minutes / 60).toFixed(1));

        durationChart = new Chart(ctx, {
            type: 'line',
            data: {
                labels: labels,
                datasets: [{
                    label: '睡眠时长(h)',
                    data: totalHours,
                    borderColor: '#2f70c7',
                    backgroundColor: 'rgba(47,112,199,0.06)',
                    fill: true,
                    tension: 0.35,
                    pointRadius: 5,
                    pointBackgroundColor: '#fff',
                    pointBorderColor: '#2f70c7',
                    pointBorderWidth: 3,
                    pointHoverRadius: 7,
                    borderWidth: 3.2
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                plugins: {
                    legend: { display: false }
                },
                scales: {
                    x: {
                        grid: { color: '#dce8f3', drawBorder: false },
                        ticks: { font: { size: 11 }, color: '#6d83a0', maxTicksLimit: 4 }
                    },
                    y: {
                        beginAtZero: true,
                        max: 12,
                        grid: { color: '#dce8f3', drawBorder: false },
                        ticks: { font: { size: 11 }, color: '#6d83a0', stepSize: 3, callback: v => v + 'h' }
                    }
                }
            }
        });
    },

    buildRatioChart(data) {
        const ctx = document.getElementById('chart-ratio').getContext('2d');
        const labels = data.map(d => d.date.slice(5));
        const deepHours = data.map(d => (d.deep_duration_minutes / 60).toFixed(1));
        const lightHours = data.map(d => (d.light_duration_minutes / 60).toFixed(1));

        ratioChart = new Chart(ctx, {
            type: 'bar',
            data: {
                labels: labels,
                datasets: [
                    {
                        label: '深睡',
                        data: deepHours,
                        backgroundColor: '#4b89dc',
                        borderRadius: 5,
                        borderSkipped: false
                    },
                    {
                        label: '浅睡',
                        data: lightHours,
                        backgroundColor: '#f4a4bb',
                        borderRadius: 5,
                        borderSkipped: false
                    }
                ]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                plugins: {
                    legend: {
                        position: 'bottom',
                        labels: { boxWidth: 12, padding: 14, font: { size: 11 }, color: '#6d83a0' }
                    }
                },
                scales: {
                    x: {
                        grid: { display: false },
                        ticks: { font: { size: 11 }, color: '#6d83a0' }
                    },
                    y: {
                        beginAtZero: true,
                        grid: { color: '#dce8f3', drawBorder: false },
                        ticks: { font: { size: 11 }, color: '#6d83a0', callback: v => v + 'h' }
                    }
                }
            }
        });
    }
};
