# ADR 0015 — O que a tela de bloqueio sabe da sessão

- Estado: adotada em 2026-12-23, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Origem: SPEC 0022
- Completa: ADR 0004

## Contexto

O ADR 0004 escolheu o bloqueio do KWin com uma tela do Orla. Essa tela roda no programa que recebe a senha. O protótipo mostra nela avisos, agenda, música, rede e bateria, que pertencem à sessão. É preciso decidir quem conta o quê a quem, e o que acontece quando um dos lados falha.

## Decisão

| Assunto | Decisão | Motivo |
|---|---|---|
| Aparência | O shell a escreve no `kscreenlockerrc` da sessão a cada mudança | A tela a lê ao abrir. Funciona com o shell parado |
| Conteúdo | O shell o entrega por `org.orla.Lock`, só com a sessão bloqueada, já sem o que a pessoa escondeu | O que não sai do shell não pode aparecer. Repetir os serviços dentro do programa que recebe a senha aumentaria o que pode falhar nele |
| Confiança | A tela trata o shell como fonte não confiável: limites de tamanho, quantidade e tipo, texto simples e PNG pequeno | Um erro no conteúdo tira os cartões, e não a senha |
| Dependências da tela | `LockScreen.qml`, `LockSession.qml` e a tela reserva só importam o Qt Quick. O resto carrega à parte | Um módulo ausente ou com defeito não impede de entrar |
| Ações | A tela envia nomes de uma lista fechada, e o shell os recusa com a sessão aberta | Outro programa da conta não ganha um atalho para desligar |
| Desbloquear | Nem o shell pode, nem existe pedido para isso | A decisão é do bloqueador e do PAM |
| Suspensão | O shell segura a suspensão até o KWin confirmar o bloqueio, no máximo 4 s | O KWin bloqueia ao receber o aviso, mas não pede para esperar |
| Botão de ligar | O Orla o assume na sessão instalada e abre a pergunta. Com a sessão bloqueada, não faz nada | O padrão do `logind` desliga na hora |
| Atalho | O do próprio bloqueador, `Super + L` | Bloqueia mesmo com o shell travado |

## Consequências

- Um programa da mesma conta pode ler o que o shell entrega à tela bloqueada. Ele já podia ler os avisos (ADR 0004).
- Se o shell cair com a sessão bloqueada, os cartões somem até ele voltar. A senha continua funcionando.
- Sem o shell, a suspensão não espera pelo bloqueio, e o botão de ligar volta ao padrão do `logind`.
- `Lock Session`, `configure` e o grupo `[Greeter][LnF]` são do `kscreenlocker`. Os testes precisam rodar a cada versão nova dele.

## Alternativas recusadas

| Alternativa | Motivo |
|---|---|
| A tela falar direto com os serviços | Mais código e mais erros possíveis no programa que recebe a senha |
| O shell gravar o conteúdo num arquivo | Avisos ficariam em disco, e a tela não saberia das mudanças |
| Bloqueio próprio do Orla | Seria uma janela comum, e não uma fronteira de segurança |

## Reversão

Sem o módulo `Orla.Lock`, a tela mostra só relógio e senha. Sem `lock_appearance`, valem os padrões do pacote.

## Fontes

- Código do kscreenlocker 6.8.4: `ksldapp.cpp`, `interface.cpp`, `greeter/greeterapp.cpp` e `settings/shell_integration.cpp`
- `systemd-inhibit(1)` e `org.freedesktop.login1(5)`: `sleep` e `handle-power-key`
