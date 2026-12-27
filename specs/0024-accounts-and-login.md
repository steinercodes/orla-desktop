# SPEC 0024 — Contas e entrada

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Etapa do roteiro: 6 (Sessão completa, login, bloqueio e portais), parte 4 de 4
- Depende de: SPECs 0010, 0014, 0021 e 0022
- ADRs relacionados: 0004, 0014, 0015 e 0017

## Problema e objetivo

O protótipo tem contas inventadas, com PIN e senha guardados no navegador. No computador, as contas, as senhas e a entrada são do sistema. Falta mostrar a conta de quem usa, deixá-la mudar o que é dela, administrar as outras contas pelo serviço do sistema, trocar de conta e ter a tela de entrada do desenho pronta para o dia em que o greetd substituir o GDM.

## Escopo

1. **A imagem da conta.** Letra, seis símbolos ou cinco papéis de parede, sobre a cor escolhida. Aparece nas Configurações, no menu de aplicativos, no bloqueio e na entrada.
2. **Seção "Contas".** Nome, cor, nome do computador, senha, outras contas e sessão.
3. **Trocar de conta.** Bloqueia a sessão e abre a tela de entrada do sistema. No menu da engrenagem (SPEC 0043; antes, no menu do Orla) e nas Configurações.
4. **Tela de entrada.** `orla-login`, cliente do greetd, com a mesma etapa de senha do bloqueio. Instalada, e não ativada.

**Fora do escopo**

- Trocar o GDM pelo greetd, criar, remover ou alterar contas deste computador, e trocar a senha real: pedem aprovação e ambiente dedicado.
- PIN, "Entrar sem trava" e dica de senha. Veja "Decisões".
- Convidado. O sistema não oferece uma conta que se apaga ao sair.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | A seção "Contas" reproduz a composição do protótipo em 1440 × 900 | Medição ao lado do protótipo e testes QML | Atendido |
| R2 | A imagem escolhida aparece nas Configurações, no menu, no bloqueio e na entrada, e fica registrada no serviço de contas do sistema | Testes QML e teste com serviço inventado | Atendido |
| R3 | Nome da pessoa e do computador mudam pelos serviços do sistema. Recusa ou valor impossível deixa tudo como estava e diz por quê | Testes com serviços inventados | Atendido |
| R4 | A senha troca pelo programa do sistema, com a atual. Senha errada, fraca ou programa mudo aparecem com o motivo | Teste com um programa inventado que usa a conversa da biblioteca do PAM | Atendido |
| R5 | Nenhuma senha aparece em registro, argumento de programa, ambiente ou arquivo | Teste e inspeção do código | Atendido |
| R6 | Criar conta pede nome e senha. Uma conta sem senha aparece assim, com o botão para criá-la | Testes com serviço inventado | Atendido |
| R7 | Remover pergunta, e só apaga os arquivos se a pessoa marcar isso | Testes QML e com serviço inventado | Atendido |
| R8 | Trocar de conta só abre a entrada depois de a sessão ficar bloqueada. Sem bloqueio ou sem serviço, não troca | Testes com serviços inventados | Atendido |
| R9 | A tela de entrada reproduz o protótipo, entra com a senha certa e trata senha errada, espera, perguntas adicionais e queda do serviço | Testes na sessão aninhada com greetd inventado | Atendido |
| R10 | A entrada mostra as contas e as sessões instaladas, e lembra a última escolha de cada conta | Testes na sessão aninhada | Atendido |
| R11 | Uso completo por teclado, nomes acessíveis, alto contraste e sem animação | Testes QML | Atendido |
| R12 | `tools/check.sh` completo; computador do proprietário inalterado | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Dono das contas | AccountsService, já instalado e usado pelo GDM. O Orla não lê nem escreve `/etc/passwd` | Serviço maduro. O polkit pergunta a senha de administração na tela do Orla (SPEC 0020) |
| Trocar a própria senha | `/usr/bin/passwd`, pela entrada e saída dele, sem terminal | Só ele confere a senha atual com o PAM e avisa os módulos que dependem dela, como o chaveiro. Pelo AccountsService seria preciso uma senha de administração, e o chaveiro ficaria com a antiga |
| Senha de outra conta | O Orla embaralha com a `libcrypt` do sistema e entrega ao AccountsService só o resultado | É o que o serviço espera. A senha não passa pelo barramento |
| Conta nova | Conta comum, com senha escolhida na hora | A alternativa do serviço deixa a conta aberta a qualquer um até a primeira entrada |
| Nome para entrar | Sai do nome da pessoa, sem acentos, e aparece antes de criar | O protótipo só pede o nome. O sistema não muda isso com facilidade depois |
| Remover | Os arquivos ficam. Apagá-los é uma opção desmarcada | O protótipo apaga tudo. Aqui os arquivos são de verdade |
| PIN | Não existe | Exigiria um autenticador próprio ou um segredo fraco para a conta inteira |
| "Entrar sem trava" | Não existe | Entrar sem senha enfraquece o computador todo, e as regras do projeto não permitem |
| Dica de senha | Não existe | Fica visível para qualquer um diante do computador |
| Nome do computador | Só o nome por extenso do `hostnamed` | É o que aparece nas telas. O nome de rede é usado por outros programas |
| Imagem da conta | Enquanto a pessoa não escolhe, vale a imagem que a conta já tem no sistema, ou a letra | Não troca a foto de ninguém sem pedido |
| "Entrar" em outra conta | Leva à tela de entrada, sem ativar a sessão dela diretamente | Uma sessão deixada aberta poderia aparecer sem senha |
| Quem abre a tela de entrada | GDM, ou o serviço comum do freedesktop (SDDM e LightDM). Com greetd, a linha explica que é preciso sair | O greetd mantém uma sessão por vez |
| Tela de entrada | A mesma cena do bloqueio, com outra conversa: o protocolo do greetd | A SPEC 0010 a separou para isso |
| Sessão escolhida na entrada | Um terceiro botão redondo, só com mais de uma sessão instalada | O protótipo não tem. Sem ele, quem usa o Orla não voltaria ao GNOME |
| Conta sem senha na entrada | Espera um "Entrar" da pessoa | Ligar o computador não pode abrir a sessão de ninguém |
| Lista de contas que não chega | Depois de 5 s, a entrada pede o nome da conta | Sem isso, uma falha do serviço de contas trancaria todos para fora |
| Conta com muitas tentativas | A espera é a do PAM. O Orla mostra a mensagem dele | O contador do protótipo seria um segundo mecanismo, sem valor |

## Projeto

| Parte | O que faz |
|---|---|
| `qml/Orla/AccountFace.qml` | A imagem redonda, em qualquer tamanho |
| `src/services/account_preferences` | A imagem e a cor escolhidas |
| `src/services/accounts` | A própria conta e as outras, pelo AccountsService |
| `src/services/computer_name` | O nome por extenso, pelo `hostnamed` |
| `src/services/password_change` | A conversa com o `passwd` |
| `src/services/login_screen` | Bloqueia e abre a tela de entrada do sistema |
| `apps/settings/qml/AccountsSection.qml`, `AccountHead.qml` | A seção. As perguntas usam os diálogos comuns das Configurações |
| `src/lock/package/contents/lockscreen/LoginScreen.qml` | A cena do bloqueio, com as contas e as sessões |
| `src/login` | `orla-login`: protocolo do greetd, contas, sessões e a memória da última escolha |
| `src/session` | `orla-start --login`: KWin e a tela de entrada, na conta do greeter |

## Plano de testes

1. Unidade: nomes, protocolo do greetd com respostas ruins, sessões instaladas, imagens e preferências.
2. Serviços inventados, num barramento próprio: AccountsService, `hostnamed`, GDM e `logind`.
3. O programa de senha é sempre um inventado. Nenhum teste chama `/usr/bin/passwd` nem o PAM deste computador.
4. A tela de entrada, na sessão aninhada, com um greetd inventado.
5. Medição da seção e da tela ao lado do protótipo.

## Evidências

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

**Fidelidade.** As Contas são conferidas contra `tests/visual/make_settings_reference.py`, e a entrada contra `make_lock_reference.py`, porque as duas telas dividem a mesma composição. Em cinco tamanhos de tela, as posições ficam a até 1 px do protótipo.

**Senhas.** `accounts` troca a senha com um programa inventado, que usa a mesma biblioteca de perguntas do PAM, e confere que ela não está nos argumentos nem no ambiente dele. `shell_accounts_password_of_a_new_account` cria uma conta na sessão aninhada e procura a senha nos arquivos da sessão, no diário e nos argumentos de todos os programas. Os testes da entrada conferem que ela não aparece no que o programa escreve. O programa real de senhas nunca é chamado pelos testes.

**Consumo da entrada**, na versão final: 226 MB, dos quais 127 MB só dela. O KWin que a mostra usa 252 MB. Terminam quando a sessão começa.

## Limitações

- Nenhuma conta, senha ou nome deste computador foi mudado, e o GDM continua sendo a entrada. A troca de senha, a conta nova, a troca de conta pelo GDM, a entrada pelo greetd e a volta ao GDM foram provadas na máquina virtual (SPEC 0037). Ela mostrou dois defeitos: as mensagens do greetd apareciam sobre a tela, e a entrada não guardava nada, porque a conta do greetd não tem pasta. A saída agora vai para o registro do sistema, e `modelos/orla-login.conf` cria a pasta.
- A entrada usa a aparência padrão do Orla. As escolhas de cada pessoa estão na pasta dela, que o greeter não pode ler. A foto vem do serviço de contas.
- O idioma da entrada é o do sistema.
- Impressão digital e chave de segurança: a conversa do greetd mostra as mensagens do PAM, mas nenhum aparelho foi testado.
- Quando o serviço de contas para sozinho por falta de uso, vale o que ele disse por último. A recusa aparece na próxima mudança.
