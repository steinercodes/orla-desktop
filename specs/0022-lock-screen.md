# SPEC 0022 — Tela de bloqueio no produto

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Etapa do roteiro: 6 (Sessão completa, login, bloqueio e portais), parte 2 de 4
- Depende de: SPECs 0010, 0014, 0018, 0019 e 0021
- ADRs relacionados: 0004, 0014 e 0015

## Problema e objetivo

A SPEC 0010 provou que o bloqueio do KWin aceita uma tela do Orla. Ela ainda mostra só relógio e senha, com textos fixos em português e aparência que ninguém escolhe. Falta ligá-la à sessão: fundo e relógio escolhidos, avisos conforme a privacidade, música, energia, os lugares de onde se bloqueia e o bloqueio na hora certa.

## Escopo

1. **Aparência escolhida.** Os quatro relógios, o papel de parede e o desfoque do protótipo; tema, contraste, movimento, texto e formato de hora iguais aos da sessão.
2. **Conteúdo da sessão.** Avisos, próximo evento, música, rede, Bluetooth e bateria, sempre conforme a privacidade escolhida.
3. **Ações na tela.** Controles de música, suspender, reiniciar e desligar, e abrir um aviso depois de entrar.
4. **Onde bloquear.** Menu da engrenagem (SPEC 0043; antes, no menu do Orla), menu de aplicativos, painel rápido, `Super + L`, Configurações e antes de suspender.
5. **Quando bloquear.** Depois de um tempo sem uso e ao suspender, sem intervalo em que a sessão apareça.
6. **Botão de ligar.** Abre a pergunta do Orla no lugar de desligar na hora.
7. **Seção "Tela de bloqueio"** nas Configurações e o atalho para ela em "Energia".
8. **Textos em inglês no código**, com a tradução do Orla.

**Fora do escopo**

- Trocar de conta, foto da conta e senha: parte 4.
- Verificar com a senha real, com suspensão real e com o botão real: pede aprovação e ambiente dedicado.
- Teclado virtual (ADR 0004).

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Os quatro relógios e a tela inteira reproduzem o protótipo em 1440 × 900 e cabem nas outras medidas | Testes QML e medição ao lado do protótipo | Atendido |
| R2 | Fundo, desfoque, contraste, movimento, texto e hora escolhidos chegam à tela, mesmo com o shell parado | Teste do arquivo escrito e testes QML | Atendido |
| R3 | O que a pessoa escondeu não sai do shell. O padrão mostra só o nome do aplicativo, sem agenda nem música | Teste do conteúdo enviado, na sessão aninhada | Atendido |
| R4 | Com a sessão aberta, o shell não entrega nada pelo canal do bloqueio e recusa as ações dele | Teste na sessão aninhada | Atendido |
| R5 | Sem o shell, com resposta malformada ou enorme, a tela continua pedindo a senha | Testes do leitor e testes QML | Atendido |
| R6 | Reiniciar e desligar pedem confirmação e avisam das janelas abertas. Um programa que impede aparece com o motivo | Testes QML e sessão aninhada com serviço inventado | Atendido |
| R7 | O aviso tocado na tela abre só depois de entrar | Teste na sessão aninhada | Atendido |
| R8 | Menus, painel rápido, atalho e Configurações bloqueiam. Sem bloqueio disponível, somem ou dizem o motivo | Teste na sessão aninhada com bloqueador inventado; o atalho é do KWin e não foi acionado | Atendido em parte |
| R9 | O tempo escolhido chega ao KWin na hora. Suspender espera o bloqueio, no máximo 4 s | Testes com bloqueador e `logind` inventados | Atendido |
| R10 | O botão de ligar abre a pergunta. Na janela de desenvolvimento, o Orla não segura nada do computador | Teste com `logind` inventado | Atendido |
| R11 | Uso completo por teclado, nomes acessíveis, alto contraste e sem animação | Testes QML | Atendido |
| R12 | `tools/check.sh` completo; computador do proprietário inalterado | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Caminho da aparência | O shell a escreve no `kscreenlockerrc` da sessão a cada mudança | A tela a lê ao abrir e não depende do shell |
| Caminho do conteúdo | A tela pergunta ao shell pelo D-Bus, só enquanto está bloqueada | O shell já conhece avisos, música e aparelhos. Repetir esses serviços no programa que guarda a senha aumentaria o que pode falhar nele |
| O que a tela aceita do shell | Tamanho, quantidade e tipos limitados; texto sempre simples; figuras só em PNG pequeno | A tela trata o shell como fonte não confiável. Um erro ali tira os cartões, nunca a senha |
| Música e bloqueio | Vídeo adia o bloqueio, música não | O protótipo espera a música. Num computador real, um disco longo deixaria a sessão aberta por horas. A música continua tocando com a tela bloqueada |
| Reiniciar e desligar bloqueado | Permitidos, com confirmação | Quem está diante do computador já pode desligá-lo pelo botão. Recusar não protegeria nada |
| "Ao iniciar" e "Ao voltar da suspensão" | A primeira linha não existe; a segunda diz "Sempre" | A entrada com senha é do sistema, e o ADR 0004 não deixa a suspensão sem bloqueio |
| "PIN ou senha" | Entra com Contas, na parte 4 | Hoje não haveria para onde levar |
| Atalho | O do próprio bloqueador do KWin, `Super + L`, listado em "Atalhos" | Bloqueia até com o shell travado. O protótipo usa `Alt + L`; a troca de `Alt` por `Super` vem do ADR 0007 |
| Botão de ligar | O Orla pede ao `logind` para tratá-lo, só fora da janela de desenvolvimento. Bloqueado, o botão não faz nada | O padrão do `logind` desliga na hora, sem perguntar |
| Suspender | O shell segura a suspensão até o KWin confirmar o bloqueio, com limite de 4 s | O KWin bloqueia ao receber o aviso, mas não pede para esperar. Sem o shell, tudo segue como antes |
| Testar sem o programa de bloqueio | A tela abre numa janela comum da sessão aninhada, com autenticação inventada; o bloqueador e o `logind` também são inventados | O laboratório com o programa original foi aprovado só para a SPEC 0010. Usá-lo aqui pede nova autorização |

## Projeto

| Parte | O que faz |
|---|---|
| `src/services/lock_preferences` | O que a pessoa escolheu sobre o bloqueio |
| `src/services/screen_lock` | Fala com o bloqueador do KWin: bloquear, saber se está bloqueado, avisar da mudança |
| `src/services/sleep_guard` | Segura a suspensão até o bloqueio e recebe o botão de ligar |
| `src/shell/lock_place` | `org.orla.Lock`: entrega o conteúdo e recebe as ações, só com a tela bloqueada |
| `src/shell/lock_appearance` | Escreve a aparência no `kscreenlockerrc` |
| `src/shell/qml/LockContent.qml` | Junta o conteúdo e aplica a privacidade |
| `src/lock/reader` | Módulo `Orla.Lock`: lê o conteúdo com limites, dentro da tela |
| `src/lock/package` | A tela |
| `apps/settings/qml/LockSection.qml` | A seção |

## Segurança e reversão

- O contrato com o programa de bloqueio (`LockScreen.qml`, `LockSession.qml` e a tela reserva) não ganha dependências. Só recebe os textos em inglês.
- A tela nunca informa ao shell nada sobre a senha, nem que houve tentativa.
- O shell não pode desbloquear: o bloqueador ignora esse pedido, e o Orla não o oferece.
- Um programa da mesma conta pode ler o que o shell entrega à tela bloqueada. É o mesmo que ele já lê dos avisos (ADR 0004).
- Reversão: retirar `Orla.Lock` deixa a tela só com relógio e senha.

## Plano de testes

1. Unidade: preferências, arquivo escrito, leitor com respostas ruins, bloqueador e `logind` inventados.
2. QML: a cena, os relógios, os cartões, os menus e a conversa com a autenticação.
3. Sessão aninhada: shell real, bloqueador inventado e a tela numa janela, com captura.
4. Medidas ao lado do protótipo e das capturas 02 e 04.
5. Verificação completa e comparação do computador.

## Evidências e limitações

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

### Medidas ao lado do protótipo (R1)

`tests/visual/make_lock_reference.py` abre a tela de bloqueio original no Firefox e mede onde cada parte está. O teste `qml_lock_scene` compara com a do Orla.

| O que foi comparado | Resultado |
|---|---|
| Quatro relógios, data, cartões, dica, botões, menu de energia e pergunta da senha | Até 1 px de diferença |
| Tamanhos | 1440 × 900, 1280 × 800, 1920 × 1080, 2560 × 1080 e 1024 × 680 |
| Texto a 85, 100 e 135 %, em seis tamanhos de tela, até 800 × 480 | Nada cortado nem sobreposto |
| Desfoque atrás da senha | Até 3 níveis de diferença em 255, em três linhas da imagem |

Imagens em `build/dev/tests/shell/output/lock-*.png` e `build/dev/tests/session/output/installed-lock.png`.

### Diferenças em relação ao protótipo

| Protótipo | Orla | Motivo |
|---|---|---|
| Botão aceso perde o tom escuro do vidro | Conserva o tom e clareia | O contraste do ícone branco passa de cerca de 2,8:1 para 4,2:1 |
| Com pouca altura, os cartões passam por cima do relógio | Aparecem menos cartões, e o resto vira "e mais n avisos" | Nada fica ilegível |
| O campo da senha não mostra o foco nas medições | Mostra a borda de foco | O teclado já está nele |

### Problemas que os testes acharam

1. No menu de energia, a segunda seta para baixo perdia o foco. Corrigido.
2. Quem segurava o Enter ao escolher "Desligar" confirmava a pergunta pela repetição da tecla. Agora nenhum botão do Orla responde à repetição.
3. A lista de ações de energia chegava vazia à tela, porque vinha do QML num formato que o JSON não conhece. Corrigido.
4. Com o texto a 135 %, "O mesmo da área de trabalho" era cortado nas Configurações. Os botões de lista agora crescem com o texto.

### Limitações

- Os testes daqui mostram a tela numa janela comum, com autenticação inventada. O programa de bloqueio original, com a senha do sistema, foi provado na máquina virtual (SPEC 0037): recusa, aceita, resiste à morte do programa que a desenha e cobre a visão geral.
- `Super + L`, a suspensão e o botão de ligar foram acionados de verdade na máquina virtual. O tempo sem uso, não: o arquivo escrito foi conferido.
- `Esc` apaga o monitor. Quem faz isso é o próprio `kscreenlocker`, antes de a tela receber a tecla, e o Orla não pode mudar. Qualquer tecla acende de novo.
- A tela reserva mostra os textos em inglês quando o próprio módulo `Orla` não carrega, porque a tradução está nele.
- Não há teclado virtual, nem outras contas na lista.
- O leitor de tela Orca não foi ouvido nesta tela.
