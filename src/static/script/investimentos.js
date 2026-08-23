const urlParams = new URLSearchParams(window.location.search);
const conta = urlParams.get('conta');

function formatarMoeda(valor) {
    return Number(valor).toLocaleString('pt-BR', { 
        style: 'currency', 
        currency: 'BRL' 
    });
}

// Enviar novo investimento
document.getElementById('formInvestimento').addEventListener('submit', async (e) => {
    e.preventDefault();
    const nome = document.getElementById('nomeInvestimento').value;
    const valor = parseFloat(document.getElementById('valorInvestimento').value);

    try {
        const response = await fetch('/api/investir', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ conta, nome, valor })
        });

        if (response.ok) {
            alert("Investimento realizado com sucesso!");
            window.location.reload(); 
        } else {
            const erroMsg = await response.text();
            alert("Erro: " + erroMsg);
        }
    } catch (err) {
        alert("Erro de conexão ao processar investimento.");
    }
});

// Resgatar investimento
async function resgatarInvestimento(nome) {
    if (!confirm(`Deseja realmente resgatar o valor de ${nome}?`)) return;

    try {
        const response = await fetch('/api/resgatar', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ conta, nome })
        });

        if (response.ok) {
            alert("Resgate realizado com sucesso! O valor foi para o seu saldo.");
            window.location.reload();
        } else {
            const erroMsg = await response.text();
            alert("Erro ao resgatar: " + erroMsg);
        }
    } catch (err) {
        alert("Erro de conexão ao resgatar.");
    }
}

// Atualização em segundo plano
async function atualizarValoresEmTempoReal() {
    try {
        const res = await fetch(`/api/dados-investimentos?conta=${conta}`);
        if (res.ok) {
            const data = await res.json();
            
            // Atualiza saldo livre
            const saldoEl = document.querySelector('.the-invest-card h2');
            if (saldoEl) saldoEl.innerText = formatarMoeda(data.saldo);

            // Atualiza lista de investimentos dinamicamente
            const container = document.querySelector('.space-y-3');
            if (container) {
                if (data.investimentos && data.investimentos.length > 0) {
                    let html = '';
                    data.investimentos.forEach(inv => {
                        html += `
                            <div class="flex justify-between items-center bg-white/5 p-4 rounded-xl border border-white/5">
                                <div>
                                    <span class="font-medium text-title block text-sm">${inv.nome}</span>
                                    <span class="text-[#30d158] font-bold text-sm">${formatarMoeda(inv.valor)}</span>
                                </div>
                                <button onclick="resgatarInvestimento('${inv.nome}')" class="the-btn-danger text-xs px-3 py-1.5 font-medium">Resgatar</button>
                            </div>
                        `;
                    });
                    container.innerHTML = html;
                } else {
                    container.innerHTML = `<p class="text-label text-sm">Você ainda não possui investimentos aplicados.</p>`;
                }
            }
        }
    } catch (err) {
        console.error("Erro ao atualizar dados em segundo plano", err);
    }
}

setInterval(atualizarValoresEmTempoReal, 1000);

// Formatação inicial ao carregar a página
window.addEventListener('DOMContentLoaded', () => {
    const elSaldo = document.querySelector('.the-invest-card h2');
    if (elSaldo) {
        let textoLimpo = elSaldo.innerText.replace('R$', '').trim();
        let numero = parseFloat(textoLimpx = textoLimpo);
        if (!isNaN(numero)) elSaldo.innerText = formatarMoeda(numero);
    }

    const valoresInvestimentos = document.querySelectorAll('.text-\\[\\#30d158\\]');
    valoresInvestimentos.forEach(el => {
        let textoLimpo = el.innerText.replace('R$', '').trim();
        let numero = parseFloat(textoLimpo);
        if (!isNaN(numero)) el.innerText = formatarMoeda(numero);
    });
});