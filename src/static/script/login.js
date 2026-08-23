function alternarAba(aba) {
    const fLogin = document.getElementById('formLogin');
    const fCadastro = document.getElementById('formCadastro');
    const bLogin = document.getElementById('tabLoginBtn');
    const bCadastro = document.getElementById('tabCadastroBtn');

    if (aba === 'login') {
        fLogin.classList.remove('hidden');
        fCadastro.classList.add('hidden');
        bLogin.className = "w-1/2 pb-3 font-semibold the-tab the-tab-active-login text-center";
        bCadastro.className = "w-1/2 pb-3 font-semibold the-tab text-center";
    } else {
        fLogin.classList.add('hidden');
        fCadastro.classList.remove('hidden');
        bCadastro.className = "w-1/2 pb-3 font-semibold the-tab the-tab-active-cadastro text-center";
        bLogin.className = "w-1/2 pb-3 font-semibold the-tab text-center";
    }
}

// Submissão do Login
document.getElementById('formLogin').addEventListener('submit', async (e) => {
    e.preventDefault();
    const conta = document.getElementById('loginConta').value;
    const senha = document.getElementById('loginSenha').value;

    const res = await fetch('/login', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ conta, senha })
    });

    if (res.ok) {
        const data = await res.json();
        window.location.href = `/painel?conta=${data.conta}`;
    } else {
        const msg = await res.text();
        alert("Erro: " + msg);
    }
});

// Submissão do Cadastro
document.getElementById('formCadastro').addEventListener('submit', async (e) => {
    e.preventDefault();
    const nome = document.getElementById('cadNome').value;
    const senha = document.getElementById('cadSenha').value;

    const res = await fetch('/api/cadastrar', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ nome, senha })
    });

    if (res.ok) {
        const data = await res.json();
        alert(`Conta criada com sucesso! O número da sua nova conta é: ${data.conta}`);
        window.location.href = `/painel?conta=${data.conta}`;
    } else {
        const msg = await res.text();
        alert("Erro ao cadastrar: " + msg);
    }
});