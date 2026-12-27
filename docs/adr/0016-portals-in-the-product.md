# ADR 0016 — Portais no produto

- Estado: adotada em 2026-12-23, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Origem: SPEC 0023
- Completa: ADR 0003

## Contexto

O ADR 0003 escolheu telas próprias para permissão, captura e compartilhamento, provadas num programa de teste. Falta levá-las ao produto e responder ao resto que um aplicativo isolado pede no dia a dia: aparência, avisos, abrir um link e manter a tela acesa.

## Decisão

| Assunto | Decisão | Motivo |
|---|---|---|
| Programa | `orla-portal`, separado do shell. O barramento o abre quando alguém pede, e ele termina com o compositor | O KWin retira da transmissão as janelas de quem a pediu. No shell, a barra e a doca sumiriam |
| Interfaces | Access, AppChooser, Inhibit, Notification, ScreenCast, Screenshot e Settings. Arquivos seguem com o GTK até a Etapa 7 | Só o que foi testado. `default=none` impede que outro backend responda no lugar |
| Avisos | O portal os repassa ao servidor de avisos do shell, com duas indicações próprias: `x-orla-only-list` e `x-orla-lock` | Uma só lista e um só "não incomodar". A norma do portal tem casos que a dos avisos não tem |
| Abrir com | Nada vem marcado, e a última escolha aparece primeiro. O nome de quem pede vem do serviço central | A mesma regra do consentimento |
| Manter a tela acesa | O shell responde por `org.kde.Solid.PowerManagement.PolicyAgent`. O portal pede ao bloqueador e ao shell | O bloqueador do KWin já repassa a esse nome os pedidos feitos a ele |
| Perguntas em excesso | No máximo três por aplicativo e vinte ao todo. As demais voltam como canceladas | Um aplicativo insistente prenderia a pessoa em perguntas |
| Aviso de compartilhamento | Fica no canto inferior esquerdo. Depois de 6,5 s vira só o símbolo, e abre com o ponteiro. Está também na lista de avisos, com o mesmo botão | Numa reunião longa ele cobriria o trabalho. A lista dá o caminho pelo teclado |
| Permissões | Configurações lê e altera o registro do serviço central. Retirar apaga a resposta, e não grava uma recusa | É o registro que faz valer. A pessoa volta a ser perguntada |
| Identidade | `orla-shell` e `orla-portal` têm entradas `.desktop` ocultas | O serviço central procura por elas quando o Qt se apresenta |

## Consequências

- `PolicyAgent` é um nome do KDE. Se o PowerDevil estiver na sessão, o Orla não o disputa, e a tela segue as regras dele.
- Impedir a suspensão, sair ou trocar de conta é aceito e não cumprido: o Orla não suspende sozinho, e a pergunta de sair já espera cada janela.
- O registro de permissões é compartilhado com GNOME e KDE. O que for retirado no Orla some também neles.
- `zkde_screencast_unstable_v1` continua sem garantia de estabilidade. Os testes de compartilhamento precisam rodar a cada versão do KWin.
- Programas não isolados continuam sem limite do sistema. A seção "Arquivos e privacidade" diz isso.

## Alternativas recusadas

| Alternativa | Motivo |
|---|---|
| Portal do GTK para avisos, aparência e "abrir com" | Aparência do GNOME, e avisos sem as regras do bloqueio |
| O portal mostrar os próprios avisos | Duas listas e dois modos silenciosos |
| Responder por `org.freedesktop.PowerManagement` e pelo `logind` | Nada os pede além do que o bloqueador já repassa |

## Reversão

Retirar `orla.portal` e `orla-portals.conf`. Os aplicativos isolados perdem essas funções no Orla, e nada muda em outros ambientes.

## Fontes

- Descrições em `/usr/share/dbus-1/interfaces/org.freedesktop.impl.portal.*.xml` e código do `xdg-desktop-portal` 1.22.2
- Código do `kscreenlocker` 6.8.4: `interface.cpp`
