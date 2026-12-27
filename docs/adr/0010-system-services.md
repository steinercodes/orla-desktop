# ADR 0010 — Serviços do sistema

- Estado: adotada em 2026-12-23, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Origem: SPECs 0016 e 0017

## Contexto

O painel rápido é a primeira parte do Orla que controla o computador. Som, brilho, luz noturna e mídia pertencem a serviços que já existem, e podem falhar, sumir ou demorar. O que for decidido aqui vale também para rede, Bluetooth, avisos e energia.

## Decisão

| Assunto | Decisão | Motivo |
|---|---|---|
| Lugar dos adaptadores | Módulo `Orla.Services` (`src/services`), usado pelo shell e pelas Configurações | Os dois mostram sempre o mesmo estado, lido do serviço. Nenhum depende do outro |
| Fonte do estado | O serviço. O Orla não guarda volume, saída nem brilho | Outro programa pode mudá-los, e o painel acompanha |
| Espera | Toda chamada é assíncrona. A mudança aparece na hora e o serviço confirma depois | Um serviço travado não trava a barra |
| Ausência | O controle some quando não existe (brilho, mídia) ou diz por que não funciona (som) | Nada de estado antigo ou inventado |
| Som | `libpulse`, com o laço de eventos do Qt em um só lugar (`SoundServer`) | Interface pública e estável, que o PipeWire atende. A API nativa exigiria refazer o que o WirePlumber já faz |
| Equalizador e som mono | Um processo do Orla, `orla-sound-filter`, com o módulo de filtros do PipeWire. Só existe enquanto há algo a mudar, e termina com o shell | Se ele falha, o WirePlumber liga o som direto à saída. Nenhum arquivo do PipeWire é alterado, então o GNOME não muda |
| Som dos avisos | Gerado pelo Orla, com a categoria de eventos do servidor | Tem volume próprio, que o servidor guarda |
| Brilho | `libkscreen`, por monitor | É a interface que o KWin oferece. Não pede permissão de sistema |
| Luz noturna | A do KWin (`kwinrc`), com o horário calculado pelo Orla | O horário do KWin depende de um serviço do Plasma que não está instalado |
| Mídia | MPRIS, direto no barramento da sessão | É o padrão de navegadores e tocadores. A capa e a barra de tempo ficam para o aplicativo Mídia |
| NetworkManager e BlueZ | D-Bus direto, com uma peça comum (`ObjectTree`) que acompanha os objetos de cada serviço | `networkmanager-qt` e `bluez-qt` não estão instaladas, e a parte necessária é pequena. A mesma peça serve depois para os discos |
| Senhas de rede | O Orla as entrega ao NetworkManager e não as guarda. O valor só existe no campo e na resposta ao serviço | O projeto proíbe guardar credenciais por conta própria |
| Quem pode pedir senha ou código | Só o programa que é dono do nome do NetworkManager ou do BlueZ no barramento | Outro programa poderia abrir uma pergunta falsa com a cara do Orla |
| Redes novas | Só para a pessoa que as adicionou | Uma rede para todas as contas exige a senha de administrador |
| Modo avião | Uma preferência do Orla sobre os dois rádios, encerrada quando alguém liga um deles | Não há um serviço comum para isso, e o estado mostrado tem de ser o real |
| Sessões de teste | `tools/run-nested.sh --services`: nenhum serviço por padrão; simulados, os de quem chamou ou os da máquina, só quando pedidos | Um teste não pode mudar o som, a rede ou os aparelhos da máquina |
| Barramento do sistema no KWin aninhado | O KWin continua com o da máquina, do qual só lê o desenho do teclado; os programas recebem o que foi escolhido | Sem ele, o teclado da sessão de teste seria sempre o americano |

## Consequências

- Entram `libpulse`, `libpipewire` e `libkscreen`, já instaladas.
- Com o equalizador ou o som mono ligados, o som passa por um processo a mais e sai em dois canais. Uma saída de 5.1 toca em estéreo enquanto eles estiverem ligados. Por isso "Plano" desliga o processo.
- O KWin só muda brilho e cores em monitores reais. Na janela aninhada, os testes conferem o que foi pedido a ele, e não a imagem.
- O volume não passa de 100%, mesmo que outro programa o tenha posto acima.
- Os programas do volume aparecem no painel com um símbolo comum, e nas Configurações com o ícone deles.

## Alternativas recusadas

| Alternativa | Motivo |
|---|---|
| `pulseaudio-qt` e `kpipewire` | Não estão instaladas, e a parte necessária é pequena |
| `libnm` | Traz outro modelo de objetos e de memória, só para um dos serviços |
| Ler as senhas de rede do chaveiro do GNOME | São de outro ambiente. O Orla pergunta uma vez |
| Equalizador por arquivo em `~/.config/pipewire` | Valeria também para o GNOME e exigiria reiniciar o som |
| Brilho por DDC/CI direto | Exige acesso ao barramento I²C, uma permissão de sistema |
| Um processo só para os serviços | Mais uma fronteira e mais memória, sem ganho enquanto há dois interessados |
| Simular serviços dentro do produto | Proibido pelo projeto. Os simulados existem só em `tests/support` |

## Reversão

Nada foi instalado e nenhuma configuração do sistema mudou. Reverter o commit tira o botão da barra e as duas seções das Configurações. O volume continua no servidor de som. A luz noturna fica em `kwinrc` da sessão do Orla.

## Fontes

- Código do PipeWire 1.6.12, do WirePlumber 0.5.21 e da `libpulse` 17
- Código do KWin 6.8.4 (`plugins/nightlight`, `outputconfiguration`) e da `libkscreen`
- Especificação MPRIS 2.2
- Referência D-Bus do NetworkManager (`SecretAgent`, `Settings`) e do BlueZ (`Agent1`, `Adapter1`, `Device1`)
- Audio EQ Cookbook, de Robert Bristow-Johnson, para conferir as faixas do equalizador
