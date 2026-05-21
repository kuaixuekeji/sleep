const login = {
    init() {
        const form = document.getElementById('login-form');
        const errorEl = document.getElementById('login-error');

        form.addEventListener('submit', async (e) => {
            e.preventDefault();
            const username = document.getElementById('login-username').value.trim();
            const password = document.getElementById('login-password').value;

            if (!username || !password) {
                errorEl.textContent = '请输入账号和密码';
                return;
            }

            const btn = form.querySelector('.btn');
            btn.textContent = '登录中...';
            btn.disabled = true;
            errorEl.textContent = '';

            try {
                const result = await api.login(username, password);
                if (result.success) {
                    app.user = result.user;
                    app.showView('dashboard');
                } else {
                    errorEl.textContent = result.error || '用户名或密码错误';
                }
            } catch (e) {
                errorEl.textContent = '网络错误，无法连接服务器';
            } finally {
                btn.textContent = '登 录';
                btn.disabled = false;
            }
        });
    }
};
