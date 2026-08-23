const inputConta = document.getElementById('contaDestino');
const divNome = document.getElementById('nomeDestinatario');

// Busca o nome do destinatário ao sair do campo
inputConta.addEventListener('blur', async () => {
    const conta = inputConta.value.trim();
    if (conta.length > 0) {
        try {
            const response = await fetch(`/api/usuario/${conta}`);
            const data = await response.json();
            if (data.encontrado) {
                divNome.innerText = `Destinatário: ${data.nome}`;
                divNome.style.color = '#30d158'; // Verde para sucesso
            } else {
                divNome.innerText = 'Conta não encontrada!';
                divNome.style.color = '#ff453a'; // Vermelho para erro
            }
        } catch (error) {
            divNome.innerText = 'Erro ao buscar conta.';
            divNome.style.color = '#ff453a';
        }
    } else {
        divNome.innerText = '';
    }
});

// Envia os dados para a API correta em formato JSON ao submeter o formulário
document.getElementById('formTransferencia').addEventListener('submit', async (e) => {
    e.preventDefault();

    const origem = document.getElementById('contaOrigem').value;
    const destino = inputConta.value.trim();
    const valor = parseFloat(document.getElementById('valor').value);

    try {
        const response = await fetch('/api/transferir', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ origem, destino, valor })
        });

        if (response.ok) {
            alert("Transferência realizada com sucesso!");
            window.location.href = `/painel?conta=${origem}`;
        } else {
            const erroMsg = await response.text();
            alert("Erro: " + erroMsg);
        }
    } catch (err) {
        alert("Erro de conexão ao realizar transferência.");
    }
});