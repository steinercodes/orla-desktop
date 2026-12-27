# SPEC 0020 — Discos, permissões e programas em segundo plano

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Etapa do roteiro: 5 (Painéis e serviços reais), parte 5 de 5
- Depende de: SPECs 0012 a 0019
- ADRs relacionados: 0010, 0011 e 0012

## Problema e objetivo

Falta ao Orla o que um ambiente completo precisa fazer sem que o protótipo mostre tudo: usar um pendrive, responder a um pedido de permissão administrativa e alcançar um programa que continua aberto sem janela. O protótipo traz a seção Armazenamento, que mede só os próprios arquivos simulados. O objetivo é ligar isso aos serviços reais com os controles que já existem, sem desenhar uma linguagem nova.

## Escopo

**1. Discos removíveis.** Um aviso quando um disco chega, com "Abrir" e "Ejetar". Enquanto está ligado, uma linha no painel rápido. Disco cifrado pede a senha. Ejetar grava tudo e diz quando pode remover.

**2. Seção Armazenamento.** O que ocupa espaço na pasta pessoal, por tipo, como no protótipo; espaço de cada disco; discos removíveis.

**3. Permissões administrativas.** Quando um programa pede uma permissão, o Orla mostra o que é, quem pediu e a senha de qual conta. Quem confere a senha é o polkit, com o PAM do sistema.

**4. Programas em segundo plano.** Os que usam o padrão StatusNotifier aparecem no painel rápido, com o ícone, a ação principal e o menu deles.

**Fora do escopo**

- Lixeira, itens e esvaziar: Etapa 7, com o aplicativo Arquivos.
- Formatar, particionar e verificar discos.
- Autenticação com a senha real: Etapa 6, em ambiente dedicado e com aprovação.
- Compartilhamentos de rede e celulares.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Resumo da seção Armazenamento igual ao protótipo, até 1 px | `qml_settings` | Atendido |
| R2 | Um disco que chega gera um aviso só, e abrir o monta e mostra a pasta no gerenciador de arquivos padrão | `discs` (`arrivesOnce`, `opens`), `shell_discs_from_the_notice` | Atendido |
| R3 | Ejetar desmonta todas as partições, desliga o disco e avisa que pode remover. Disco em uso não é ejetado, e a pessoa sabe por quê | `discs` (`ejects`, `busy`), `shell_discs_from_the_panel` | Atendido |
| R4 | Disco removido sem ejetar gera um aviso de que algo pode ter se perdido | `discs` (`takenOutTooEarly`), `shell_discs_taken_out_too_early` | Atendido |
| R5 | Disco cifrado pede a senha, aceita nova tentativa e nunca a guarda nem registra | `discs` (`password`), `shell_discs_password`, que também procura a senha em arquivos e registros | Atendido |
| R6 | Partições de sistema, ocultas ou de troca não aparecem como disco da pessoa | `discs` (`onlyWhatThePersonBrings`) | Atendido |
| R7 | O tamanho por tipo vem dos arquivos reais, é medido só com a seção aberta, para quando ela fecha e não é guardado | `storage`, `shell_discs_from_the_settings` | Atendido |
| R8 | Um pedido de permissão mostra a mensagem, o programa e a conta. Senha errada permite tentar de novo; cancelar recusa o pedido | `permissions`, `shell_permissions_allowed`, `_refused`, `_one_after_the_other`, `_other_account` e `_the_shell_ends_while_it_asks` | Atendido |
| R9 | O Orla não confere nem guarda senha, não substitui outro agente e não se registra na sessão do computador durante o desenvolvimento | `permissions` (`neverInDevelopment`, `onlyPolkitAsks`), `shell_permissions_never_for_the_computer` | Atendido |
| R10 | Um programa em segundo plano aparece com nome, ícone e menu, e some quando termina | `background`, `shell_background_real_programs`, `_click` e `_programs_come_back` | Atendido |
| R11 | Menu com submenus, marcas e itens desligados funciona por teclado | `background` (`menuOfAProgram`), `shell_background_real_programs` | Atendido |
| R12 | Texto, ícone ou menu malformado, enorme ou infinito não trava nem enche a memória | `background` (`hostile`, `endless`, `silent`), `permissions` (`hostileTexts`), `discs` (`names`) | Atendido |
| R13 | Se outro programa já for o dono do nome do serviço, o Orla não o toma | `background` (`neverPushesAnotherAside`) | Atendido |
| R14 | Tudo por teclado e com nome para leitor de tela; texto de 85 a 135% | `qml_quick`, `qml_settings` e os testes de sessão, todos por teclado | Atendido |
| R15 | Nenhum consumo parado; `tools/check.sh` completo; computador do proprietário inalterado | Medidas e comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Onde ficam os programas em segundo plano | Uma linha no painel rápido, "Em segundo plano", que abre uma página. Só aparece quando há algum | O protótipo não tem bandeja na barra. Colocar ícones de terceiros nela mudaria o desenho aprovado |
| Discos no painel rápido | Uma linha por disco removível, só enquanto está ligado | Ejetar precisa estar a dois cliques |
| Montar sozinho | Não. O disco é montado quando a pessoa escolhe "Abrir" | Um disco desconhecido não deve ser lido sem que alguém queira |
| UDisks2 | Direto pelo D-Bus, com o mesmo `ObjectTree` da rede e do Bluetooth | A Solid também lê os discos reais pelo udev, e um teste não pode enxergá-los |
| Agente de permissões | Próprio, com a biblioteca `polkit-qt6` já instalada | Os agentes prontos trazem a aparência de outro ambiente e exigiriam instalação. A biblioteca faz a parte de segurança |
| Pedido de permissão | A pergunta do Orla, com foco no campo e sem botão padrão de aceitar vazio | É o mesmo componente das senhas de rede |
| Vários pedidos | Um de cada vez, na ordem | Duas senhas na tela confundem quem pediu o quê |
| Menu de um programa | Nos menus do Orla. Um submenu ocupa o lugar do anterior e tem "Voltar" | Os menus do Orla não têm níveis lado a lado |
| Nome do programa | O do aplicativo instalado que corresponde ao processo; sem ele, o título que o programa informa | O Discord, por exemplo, informa só `discord_status_icon_1` |
| Medida dos arquivos | Imagens, textos, músicas e vídeos da pasta pessoal, sem pastas ocultas, sem seguir atalhos e sem sair do disco | É o que o protótipo mostra, e nada fica guardado |

## Projeto

| Parte | O que faz |
|---|---|
| `src/services/discs` | Discos e partições do UDisks2: abrir, destravar e ejetar |
| `src/services/storage` e `home_files` | Medem a pasta pessoal por tipo, em segundo plano e com interrupção |
| `src/services/permissions` | Agente do polkit: fila de pedidos, tentativas e cancelamento |
| `src/services/background_programs` | StatusNotifierWatcher e Host: lista, ícones e ações |
| `src/services/program_menu` | Cliente do `com.canonical.dbusmenu` |
| `src/shell/qml` | Linhas e página no painel rápido, perguntas de senha, avisos |
| `apps/settings` | Seção Armazenamento |

## Segurança e privacidade

- A senha de permissão vai da pergunta para a sessão do polkit e é apagada do campo. O Orla não a compara, guarda, repete nem registra.
- Só se registra como agente numa sessão chamada `Orla`, ou no barramento simulado dos testes. Nos testes, a sessão do polkit também é simulada, para que nenhuma senha chegue ao PAM do computador.
- A mensagem vem do polkit; o nome e o comando do programa vêm de quem pediu e aparecem como texto simples e com limite.
- Montagens usam `nosuid` e `nodev`, que o UDisks2 já impõe.
- Um ícone é lido só da pasta que o programa indica, com limite de tamanho. Um menu tem limite de itens e de níveis.

## Reversão

Reverter o commit. Nada fica guardado além das preferências.

## Evidências e limitações

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

### Programas reais (R10, R11)

Um programa Qt com `QSystemTrayIcon` e um programa com a `libayatana-appindicator`, a biblioteca que a maioria dos programas GTK usa. Os dois apareceram com nome e ícone, e o menu respondeu por teclado e por ponteiro.

### Medições (R15)

Versão de entrega, na RTX 4060 Ti, com `python3 tests/shell/measure_background.py release`, um disco e quatro programas:

| Situação | Resultado |
|---|---|
| Parado, com e sem um menu aberto | 0,0 a 0,1% de um núcleo |
| Um programa que muda 50 vezes por segundo | 6,5% de um núcleo no shell, sem crescer |
| Memória própria do shell no início e depois de abrir o menu 100 vezes | 287 e 294 MiB |
| Seção Armazenamento com 100 mil arquivos | Medidos antes de a janela terminar de abrir (0,48 s), com 0,38 s de processador ao todo |

### Diferenças em relação ao protótipo

- **Linhas de discos e de programas** no painel rápido, só quando há algum. O protótipo não os prevê.
- **Lixeira** fica fora da seção até o aplicativo Arquivos existir.

### Problemas que os testes acharam

1. O anel de foco sumia quando uma janela voltava a ficar ativa. Agora volta, em todas as janelas do Orla.
2. Um submenu aberto pelo teclado não marcava a primeira linha. Corrigido.
3. As perguntas sem campo tinham 14 px a mais que as do protótipo. Corrigido.
4. A leitura dos ícones enviados por programas não liberava a mensagem. Corrigido.
5. A biblioteca `polkit-qt6` perde 40 bytes a cada tentativa de senha. O Orla cria a identidade direto pelo polkit.

### Dois enganos durante o desenvolvimento

- Nas primeiras execuções de `tst_permissions`, a conversa inventada enviou ao polkit real respostas com códigos inventados. Ele as recusa de quem não é administrador. Nenhuma senha foi enviada e nada mudou. Agora o teste só conhece o barramento dele.
- `kwin_wayland_wrapper --help` publicou na sessão do proprietário um `WAYLAND_DISPLAY` que não existia. O valor foi devolvido em poucos minutos e conferido. A regra para não repetir está em `docs/desenvolvimento-aninhado.md`.

### Limitações

- Os testes daqui usam um UDisks2 inventado. Pendrives FAT e NTFS com o serviço de verdade foram provados na máquina virtual (SPEC 0037), que achou um defeito: um disco que só aceita leitura não abria. Agora ele abre para leitura, com aviso. Um disco cifrado real ainda não foi experimentado.
- A senha real de permissão foi pedida e conferida pelo sistema ao criar uma conta na máquina virtual (SPEC 0037).
- Com cartões num leitor, "Ejetar" solta só o cartão, e o leitor continua ligado.
- O Orla não substitui outro agente de permissões que já esteja na sessão.
- O leitor de tela Orca foi usado nas Configurações, no menu, no painel rápido e nas Notas (SPEC 0037). Aqui, só a árvore de acessibilidade foi conferida.
