const urlParams = new URLSearchParams(window.location.search);
const conta = urlParams.get('conta');

function formatarMoeda(valor) {
    return Number(valor).toLocaleString('pt-BR', { 
        style: 'currency', 
        currency: 'BRL' 
    });
}

async function atualizarPainel() {
    if (!conta) return;
    try {
        const res = await fetch(`/api/dados-painel?conta=${conta}`);
        if (res.ok) {
            const data = await res.json();

            // Atualiza o saldo formatado perfeitamente
            document.getElementById('saldoUsuario').innerText = formatarMoeda(data.saldo);

            // Atualiza a lista de investimentos (se zerar, some e mostra a mensagem de vazio)
            const container = document.getElementById('listaInvestimentos');
            if (data.investimentos && data.investimentos.length > 0) {
                let html = '';
                data.investimentos.forEach(inv => {
                    html += `
                        <div class="flex justify-between items-center bg-white/5 p-4 rounded-xl border border-white/5">
                            <span class="font-medium text-title text-sm">${inv.nome}</span>
                            <span class="text-[#30d158] font-bold text-sm">${formatarMoeda(inv.valor)}</span>
                        </div>
                    `;
                });
                container.innerHTML = html;
            } else {
                container.innerHTML = `<p class="text-label text-sm">Você ainda não possui investimentos aplicados.</p>`;
            }
        }
    } catch (err) {
        console.error("Erro ao atualizar o painel", err);
    }
}

// Atualiza a cada 1 segundo
setInterval(atualizarPainel, 1000);

// Formatação inicial ao carregar a página
window.addEventListener('DOMContentLoaded', () => {
    const elSaldo = document.getElementById('saldoUsuario');
    if (elSaldo) {
        let textoLimpo = elSaldo.innerText.replace('R$', '').trim();
        let numero = parseFloat(textoLimpo);
        if (!isNaN(numero)) elSaldo.innerText = formatarMoeda(numero);
    }

    const valoresInvestimentos = document.querySelectorAll('.text-\\[\\#30d158\\], .text-green-600.font-bold');
    valoresInvestimentos.forEach(el => {
        let textoLimpo = el.innerText.replace('R$', '').trim();
        let numero = parseFloat(textoLimpo);
        if (!isNaN(numero)) {
            el.innerText = formatarMoeda(numero);
            el.className = "text-[#30d158] font-bold text-sm";
        }
    });
});