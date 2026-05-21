const app = {
    currentView: null,
    user: null,

    async init() {
        // Try restoring session
        try {
            const result = await api.checkSession();
            if (result.success && result.user) {
                this.user = result.user;
                this.showView('dashboard');
                return;
            }
        } catch (e) { /* not logged in */ }
        this.showView('login');
    },

    showView(viewName) {
        document.querySelectorAll('.view').forEach(v => v.classList.add('hidden'));
        const target = document.getElementById(viewName + '-view');
        if (target) target.classList.remove('hidden');
        this.currentView = viewName;

        if (viewName === 'dashboard') {
            dashboard.init();
        } else {
            login.init();
        }
    },

    async logout() {
        try { await api.logout(); } catch (e) { /* ignore */ }
        this.user = null;
        this.showView('login');
    }
};

document.addEventListener('DOMContentLoaded', () => app.init());
