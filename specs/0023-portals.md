# SPEC 0023 — Portais no produto

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Etapa do roteiro: 6 (Sessão completa, login, bloqueio e portais), parte 3 de 4
- Depende de: SPECs 0009, 0014, 0018, 0019, 0021 e 0022
- ADRs relacionados: 0001, 0003 e 0016

## Problema e objetivo

A SPEC 0009 provou as telas de consentimento para captura e compartilhamento, num programa de teste. Na sessão instalada, porém, nenhum portal do Orla existe: um aplicativo isolado não consegue abrir um link, avisar, capturar a tela nem saber se o tema é escuro. O objetivo é levar a prova ao produto e completar o que um aplicativo isolado precisa no dia a dia.

## Escopo

1. **Programa `orla-portal`**, separado do shell e iniciado pelo barramento quando alguém pede.
2. **Consentimento** (da SPEC 0009): permissão, captura e compartilhamento, com o aviso enquanto alguém vê a tela.
3. **Aparência**: tema claro ou escuro, cor de destaque, contraste e movimento reduzido, os mesmos da sessão, também para os aplicativos não isolados que perguntam ao portal.
4. **Avisos** de aplicativos isolados, na mesma lista dos outros e com as mesmas regras.
5. **Abrir com**: a escolha do aplicativo que abre um link ou arquivo.
6. **Manter acordado**: um aplicativo que toca um vídeo impede que a tela apague ou bloqueie. Vale também para os programas não isolados que pedem isso ao bloqueador, pelo nome que todos usam.
7. **Permissões** na seção "Arquivos e privacidade" das Configurações: ver e retirar o que foi permitido ou negado.
8. **Instalação**: a descrição do portal, a escolha dos backends e a unidade do serviço.

**Fora do escopo**

- Tela própria de arquivos: Etapa 7, com o aplicativo Arquivos. Até lá, o GTK.
- Controle remoto, atalhos globais de outros aplicativos, imprimir, e-mail, chaveiro, papel de parede e execução em segundo plano: continuam indisponíveis para os aplicativos isolados.
- Captura de tela por um atalho do próprio Orla: o design aprovado não tem.
- Da seção "Arquivos e privacidade" do protótipo, os ajustes de arquivos e "Limpar": Etapa 7, com os aplicativos Arquivos e Avisos. "Favoritos do Navegador" não se aplica, porque o navegador é externo.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | O portal roda fora do shell, abre só quando pedido e fecha com a sessão. Se cair, a próxima chamada o abre de novo | Teste na sessão aninhada e na instalada | Atendido |
| R2 | Todos os requisitos de consentimento da SPEC 0009 (R5 a R8 e R11 a R13) valem no produto | Os testes da prova, contra o programa do produto | Atendido |
| R3 | Mudar tema, destaque, contraste ou movimento no Orla chega a um aplicativo aberto em até 1 s | Cliente do portal e um programa GTK real | Atendido |
| R4 | Aviso de um aplicativo isolado aparece com nome, texto, imagem e botões, pode ser retirado por ele, e a resposta chega a ele | Cliente isolado de teste | Atendido |
| R5 | Um aviso que pede para não aparecer no bloqueio não aparece, mesmo com "Mostrar tudo" | Teste de serviço e do conteúdo do bloqueio | Atendido |
| R6 | "Abrir com" mostra os aplicativos possíveis, abre o escolhido em primeiro plano e não abre nada se a pessoa desistir | Cliente isolado de teste | Atendido |
| R7 | Com vídeo tocando, a tela não apaga nem bloqueia, pelo portal e pelo pedido ao bloqueador. Encerrado ou morto o aplicativo, volta ao normal | Sessão aninhada, com serviços de energia simulados | Atendido |
| R8 | As Configurações mostram cada permissão guardada, com o nome do aplicativo, e a retiram. Depois disso ele volta a ser perguntado | Teste com o registro real de permissões em sessão isolada | Atendido |
| R9 | Texto, imagem, som ou quantidade abusiva não trava o portal nem o shell | Testes de limites | Atendido |
| R10 | Só as interfaces testadas aparecem para os aplicativos. Os portais do GNOME e do KDE continuam iguais | Lista na sessão instalada e comparação do computador | Atendido |
| R11 | Diálogos iguais aos do protótipo, em cinco tamanhos, com teclado, leitor de tela e texto de 85 a 135% | Medidas da SPEC 0009 e testes QML | Atendido |
| R12 | `tools/check.sh` completo; computador do proprietário inalterado | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Código da prova | Passa a `src/portal`. Os testes de `tests/portals` ficam e usam o programa do produto | Duas cópias de uma tela de consentimento acabariam diferentes |
| Avisos | O portal os repassa ao servidor de avisos da sessão | Uma só lista, com um só "não incomodar" |
| Ação de aviso com o aplicativo fechado | O portal o abre pelo barramento, como a norma pede | O aviso dura mais que o programa |
| Escolha em "Abrir com" | Nada vem marcado; a última escolha aparece primeiro | A mesma regra do consentimento |
| Manter acordado | O shell responde ao nome a que o bloqueador do KWin repassa os pedidos dos programas, `org.kde.Solid.PowerManagement.PolicyAgent` | Sem isso, o pedido evita o bloqueio, mas a tela apaga |
| Impedir sair ou trocar de conta | O portal aceita o pedido e não o cumpre | A pergunta de sair já espera cada janela fechar |
| Aviso de compartilhamento | No canto inferior esquerdo. Depois de 6,5 s encolhe até o símbolo, e abre com o ponteiro em cima. Está também na lista de avisos, com o botão de encerrar | Numa reunião longa, o aviso inteiro cobriria o canto da tela. O símbolo nunca some. O aviso na tela não recebe o teclado, e a lista recebe |
| Perguntas em excesso | Três por aplicativo e vinte ao todo | Um aplicativo insistente prenderia a pessoa |
| Janelas com o mesmo nome | A lista mostra também o tamanho e a área de trabalho | Sem isso, a pessoa pode compartilhar a errada |
| Permissão retirada | O registro volta a "não perguntado", e não a "negado" | Retirar não é proibir |
| Permissões mostradas | Captura, avisos, câmera e microfone, localização, impedir o descanso e modo de jogo | São as que o serviço central guarda e faz cumprir |

## Projeto

| Parte | O que faz |
|---|---|
| `src/portal/requests` | Pedidos e sessões do barramento, com cancelamento |
| `src/portal/consent_*`, `choices`, `screenshot_*`, `screen_*` | Da prova: fila de perguntas, opções, imagem e transmissão |
| `src/portal/settings_portal` | Aparência, a partir de `src/settings` |
| `src/portal/notification_portal`, `notice_messenger` | Repasse de avisos e de respostas |
| `src/portal/sharing_notices` | O que está compartilhado, na lista de avisos |
| `src/portal/app_chooser_portal` | "Abrir com" |
| `src/portal/inhibit_portal` | Manter acordado, com o bloqueador do KWin e o shell |
| `src/services/keep_awake` | No shell: quem pede para manter a tela acesa |
| `src/services/app_permissions`, `permission_store` | Registro de permissões do serviço central, para as Configurações |
| `resources/portal`, `resources/programs` | `orla.portal`, `orla-portals.conf`, serviço, unidade e as entradas ocultas dos dois programas |

## Segurança e privacidade

- Todo texto vindo de um aplicativo aparece sem formatação e com tamanho limitado. O nome mostrado vem da identificação do serviço central, e não do aplicativo.
- Os limites da ADR 0003 continuam: nada marcado, foco em "Cancelar", nada lembrado em compartilhamento.
- O portal não registra títulos de janela, textos de aviso nem nomes de arquivo.
- Programas não isolados continuam podendo capturar sem o portal (ADR 0001). A seção de permissões diz isso.
- O registro de permissões é o mesmo do GNOME e do KDE. Nos testes, ele fica numa pasta própria.

## Plano de testes

1. Lógica: fila, fontes, arquivo, avisos, aparência, escolha, inibição e permissões, cada uma antes do código.
2. QML dos diálogos e da seção.
3. Integração na sessão aninhada, com PipeWire, pasta de execução e registro próprios.
4. Sessão instalada: ativação pelo barramento e lista de interfaces.
5. `tools/check.sh`, provas anteriores e comparação do computador.

## Reversão

Reverter o commit e recompilar. Na sessão instalada, remover `orla.portal` e `orla-portals.conf` faz os portais do Orla sumirem; os de outros ambientes não mudam.

## Evidências e limitações

### Resultado

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

### O que foi provado

| Requisito | Evidência |
|---|---|
| R1 | `session_portals`: na sessão instalada, o barramento abre o `orla-portal` pela unidade do systemd (simulado), ele responde, é morto, volta na chamada seguinte e termina com a sessão. O próprio Qt consulta o portal quando o shell abre, por isso a cadeia toda sobe com a sessão, em cerca de 0,4 s |
| R2 | Os testes da prova, agora contra o programa do produto: `portal_consent_*`, `portal_sharing_*`, `portal_appearance_*`, `portal_services_*` e `portal_isolation_*` |
| R3 | `portal_settings_*`: cliente do portal e um programa GTK 4 com libadwaita, que troca tema, contraste e destaque em até 1 s |
| R4 | `portal_notices_*`, com um aplicativo isolado em `bwrap`: nome, texto, imagem, botões, retirada e resposta com o token de foco |
| R5 | `notices` (serviço), `portal_notices` (tradução das indicações) e `shell_lock_notice_that_is_not_for_this_screen`, com "Mostrar tudo" ligado |
| R6 | `portal_open_with_*`: link e arquivo, com o aplicativo escolhido em primeiro plano, e desistência |
| R7 | `portal_awake_*` e `keep_awake`, com os mesmos pedidos que o `kscreenlocker` 6.8.4 faz |
| R8 | `portal_permissions_*` (sessão), `portal_permissions` (serviço) e `qml_settings`, todos com o registro real em pasta própria |
| R9 | `portal_notices_too_much_does_not_stop_anybody` (400 avisos de 30 mil letras), `consent_queue` (mil perguntas), `choices`, `screenshot_file` e `keep_awake` |
| R10 | `portal_services_applications_see_only_what_was_configured`, `session_portals` e a comparação do computador |
| R11 | `portal_appearance_*`, `qml_portal` (85, 100 e 135%, teclado e leitor) e `portal_sharing_ends_from_the_list_by_keyboard` |

**Consumo**, na versão final e sem outro programa com que dividir as bibliotecas: 93 MB parado, 168 MB depois da primeira pergunta, e os mesmos 169 MB depois de sessenta. Parado, 0 s de processador em 20 s.

### Encontrado e corrigido no caminho

- A escolha em "Abrir com" se perdia se a lista de aplicativos mudasse com a pergunta aberta. O teste QML mostrou, e a lista passou a mudar só as linhas diferentes.
- O leitor de tela não sabia que cartões, cores e opções são marcáveis: o Qt apaga essa informação ao ligar a acessibilidade. Corrigido também nas Configurações e no "Não incomodar".
- Um aplicativo instalado numa conta sem `~/.local/share/applications` só ganhava nome depois de reiniciar o shell.
- O Chrome aparecia duas vezes em "Abrir com", porque instala duas entradas iguais. Agora há uma.
- Um aviso podia trazer o caminho de um arquivo da pessoa como ícone. O portal recusa.

### Limitações

- Testado com aplicativos isolados por `bwrap`, com a mesma identificação do Flatpak. Nenhum Flatpak real foi instalado.
- O Firefox real tem um teste à parte (`test_firefox.py`), só para rodar à mão.
- O GTK desenha a escolha de arquivos até a Etapa 7.
- Câmera e localização dependem dos serviços do computador. A seção mostra e retira a permissão; o uso real não foi testado.

## Fontes

- Descrições em `/usr/share/dbus-1/interfaces/org.freedesktop.impl.portal.*.xml`, do `xdg-desktop-portal` 1.22.2
- Código do `xdg-desktop-portal` 1.22.2: `open-uri.c`, `inhibit.c`, `notification.c` e `xdp-types.h`
- Código do `kscreenlocker` 6.8.4: `interface.cpp`
- https://specifications.freedesktop.org/idle-inhibit/latest/
