# Arquitetura — Orla Desktop v3

Shell e aplicativos próprios, KWin original, Wayland, Qt 6/QML, C++ e CachyOS. A arquitetura prioriza robustez, integração com infraestrutura madura e identidade visual integralmente autoral.

## Decisões fechadas

1. Não instalar nem iniciar o Plasma Shell como parte da sessão Orla. Nunca modificar ou manter um fork do KWin.
2. Qt 6/QML para UI nativa e C++ para modelos, integrações e serviços. KWin 6.8 e Qt 6.11 foram os alvos inicialmente planejados: confirmar as versões efetivamente instaladas, disponibilidades e limites após a etapa 1; não assumir que são versões ou pisos já validados.
3. Reutilizar bibliotecas não visuais quando isso reduzir riscos; não reimplementar infraestrutura madura só por ter origem no KDE.
4. Preservar a aparência aprovada do protótipo. Ilhas, seis estilos, seis destaques, ícones, fontes e animações; vidro 62 no preset de referência, opção sólida 0 e fallback sólido. O protótipo é somente referência, não tecnologia de produção.
5. Nove aplicativos nativos. Navegador e terminal são externos (ver `docs/aplicativos.md` e `dados/native-profile.json`).
6. Atalhos globais com Meta, teclas multimídia e atalhos convencionais sem conflito; Ctrl permanece livre para aplicativos. `dados/atalhos.json` registra intenção nativa e equivalência web.
7. Vários monitores: barra em todos, dock no principal, papel de parede por saída. Escala fracionária e mudanças de saída devem funcionar.
8. Escopo desktop, não celular. Desenvolver diretamente no CachyOS da máquina de trabalho, em janela KWin aninhada. Uma máquina virtual prova o que não deve ser tentado nele (`tests/vm`). Consultar docs/desenvolvimento-aninhado.md.

## Fronteira com o KDE: independência visual, não reinvenção técnica

| Infraestrutura | Política |
|---|---|
| KWin e interfaces públicas documentadas | Permitidos; compositor principal |
| LayerShellQt | **Preferencial** para integrar superfícies layer-shell aos QWindows; criar adaptador estreito, sem tema KDE |
| KDecoration3 | Permitida para plugin próprio de decorações gerenciadas pelo servidor |
| kscreenlocker | Priorizar a implementação mantida; validar capacidade de QML próprio sem plasmashell; não substituir PAM |
| Qt, QtDBus, Qt Multimedia, QtQuick.Templates | Permitidos; templates sem visual existente e controles autorais |
| KConfig Core, KService, KWindowSystem, KIO Core, Solid, NetworkManagerQt, BluezQt, outras bibliotecas não visuais consolidadas | Permitidas mediante justificativa breve: API suportada, dependências, licença, estabilidade, benefício; sem chamar diálogos visualmente incompatíveis dentro da experiência nativa |
| Infraestrutura de portais, permissões, chaveiro e serviços freedesktop existentes | Preferir implementações mantidas; verificar compatibilidade e ausência de dependência operacional do Plasma Shell |
| Dependências transitivas do KWin | Permitidas; não confundir estar instalado com ser base visual |
| Plasma Shell, plasmoides, Breeze e Kirigami como interface do Orla, aplicativos KDE como componentes obrigatórios | Fora do escopo; não reproduzir a aparência de KDE; candidatos de infraestrutura não devem puxar a sessão KDE |
| API privada QtWaylandClient, ABI interna do KWin, fork de compositor | Evitar. Exceção requer prova de necessidade, adaptador isolado, análise de manutenção, autorização e plano de fallback |

A camada de integração com surfaces usa a interface de `LayerShellQt::Window` da versão instalada. `LayerShellQt::Shell::useLayerShell()` está obsoleto e não é necessário desde o Qt 6.5. Configure antes de mapear as superfícies, seguindo a documentação da versão. A biblioteca não define o visual.

CI deve auditar módulos importados, vínculos diretos e dependências; não bloquear toda ocorrência de KF6. Lista de infraestrutura aprovada e alterações versionadas em ADRs; falhar quando houver imports visualmente proibidos, dependência nova não avaliada ou API privada não autorizada. Documente distinção entre dependência direta e transitiva.

## Responsabilidades

| Parte do design | Implementação |
|---|---|
| Wallpaper, ícones, widgets | Superfície de fundo por saída |
| Barra / dock / painéis rápidos | Superfícies layer-shell com posição, região de entrada e zonas exclusivas coerentes |
| Abertura, foco, minimização, restauração, encaixe e mudança de área | KWin gerencia janelas reais; Orla solicita operações e observa eventos |
| Título e botões | Plugin KDecoration3 com visual próprio para decorações de servidor |
| Painel rápido, medidor e seções de aparelhos | Adaptadores de `src/services` sobre os serviços do sistema, usados pelo shell e por Configurações (ADR 0010) |
| Visão geral | Shell desenha; efeito compilado do KWin só reduz e move as janelas (ADR 0009) |
| Atalhos e encaixes especiais | APIs/scripts suportados da versão instalada |
| Bloqueio | O do KWin (kscreenlocker) com tela própria; autenticação PAM (ADR 0004). O shell conta à tela o que mostrar, conforme a privacidade (ADR 0015) |
| Login | GDM mantido por enquanto. `orla-login`, cliente do greetd com a mesma tela do bloqueio, fica instalado e não ativado (ADRs 0004 e 0017) |
| Início, recuperação e fim da sessão | `orla-start`, chamado pelo gerenciador de login (ADR 0014) |
| Aplicativos nativos | Processos separados, módulo visual Orla |
| Navegador / terminal | Lançamento e controle de aplicativos externos, por desktop entry |

O compositor tem autoridade sobre posição, foco, estado de janelas e monitores. O cliente Wayland comum não pode arbitrar posicionamento global ou acessar buffers de outras janelas livremente. Não portar o gerenciador simulado `orla-janelas.js` como autoridade de janelas reais.

## Organização recomendada (nomes técnicos em inglês)

```
src/surfaces       LayerShellQt; regiões de entrada e âncoras
src/compositor     adaptador KWin; protocolo, capacidades e D-Bus
src/services       rede, áudio, Bluetooth, energia, contas, avisos, permissões
src/sound-filter   processo do equalizador e do som mono
src/clipboard      processo que guarda o que foi copiado quando o programa de origem fecha
src/shell          orla-shell
src/launcher       descoberta/execução segura de aplicativos
src/settings       preferências, para todos os programas
src/shortcuts      tabela de atalhos, para o shell e Configurações
src/app            base dos aplicativos próprios: janela, página, diálogos
src/session        orla-start e orla-session: início, vigia e fim da sessão
src/lock           tela de bloqueio, no pacote que o kscreenlocker carrega, e o módulo que lê o conteúdo da sessão
src/portal         orla-portal: o que os aplicativos pedem à sessão, com as telas de consentimento
src/login          orla-login: a tela de entrada, cliente do greetd
qml/Orla           Theme, Icon, IconPaths, controles
kwin/decoration    plugin KDecoration3
src/overview       efeito compilado da visão geral
kwin/scripts       comportamento/encaixes
apps/<name>        somente os 9 aplicativos próprios
resources/session  o que a sessão pede ao KWin e ao bloqueio
resources/login    entrada do gerenciador de login e alvo do systemd
resources/portal   descrição, escolha e serviço dos portais
resources/programs entradas que identificam o shell e o portal
packages           PKGBUILD, gancho do pacman e montagem sem instalar
tests              testes unitários, QML, integração e compatibilidade
```

É uma proposta de estrutura, não arquivos já implementados. `Orla Compositor Interface` deve abstrair capacidades e operações; um backend KWin inicialmente, sem trabalho paralelo em Labwc.

## Superfícies e monitores

- Definir camada e configuração antes de mapear; usar geometria lógica, não pixels físicos fixos. Só reservar zona exclusiva quando necessário; maximização deve respeitar área útil.
- Dock auto-ocultável libera reserva quando o design assim pede. Zonas de borda, seleção por teclado, eventos de foco e notificações devem coexistir sem roubar entrada.
- Superfícies de tamanho do conteúdo e sombra quando possível; regiões de entrada transparentes só nas áreas interativas. No modo Ilhas manter as três áreas visíveis do protótipo; uma ou mais superfícies conforme o teste de recortes e zonas exclusivas, sem alteração perceptível.
- Monitor principal, hotplug, escalas diferentes, suspensão/retomada e mudança de resolução: recalcular sem perder janelas nem criar regiões inacessíveis.
- Estado visual deve ser derivado das capacidades do compositor, não de valores fixos. Não inventar monitores ou previews de janelas.

## Vidro e animações

- Preserve o visual do preset Ilhas e capturas. O valor 62 vem do protótipo e é um parâmetro de material Orla, não uma medida universal de intensidade do compositor. 0 dá visual sólido. A folha de conteúdo continua sólida.
- Verifique se `ext-background-effect-v1` está anunciado, se há capacidade real de blur, se a versão do KWin aceita regiões recortadas, e a ordem de destruição de objetos. Protocolo em evolução: não tratar como ABI imutável.
- Implemente por adaptador suportado; camada transparente deve ter fallback sólido imediato quando blur não está disponível, no modo de economia ou no alto contraste. Não use captura de tela como substituição de blur. Se o KWin só oferecer intensidade global, não anuncie controle independente por janela quando não implementável.
- Animações internas em QML; efeitos que manipulam janelas de terceiros no KWin, por APIs/efeitos suportados. Evitar conflito com efeitos existentes. Respeitar movimento reduzido e manter recuperação se o efeito falhar.

## Janelas e dock

- Descobrir as interfaces Wayland anunciadas na versão alvo. Para lista/controle de janelas do KWin investigar `org_kde_plasma_window_management` e para áreas `org_kde_plasma_virtual_desktop_management`; não presumir disponibilidade de `wlr-foreign-toplevel-management`. No KWin 6.8.4, interfaces restritas são negadas só a clientes isolados; programas não isolados do usuário têm acesso, e o Orla não promete proteção contra eles (ver `docs/adr/0001-kwin-privileged-interfaces.md`). Repetir o teste de rejeição a cada atualização relevante do KWin.
- Mapear app_id para desktop entry, inclusive janelas XWayland por mecanismo apropriado. Dock deve refletir estados reais, multitarefa e múltiplas janelas.
- Atalhos globais: avaliar interfaces documentadas do KWin, KGlobalAccel e ShortcutHandler no contexto de efeito/script; reservar apenas atalhos do Orla e tratar conflitantes.
- Decoração: 42 px, três desenhos de botões, dois lados, título no início/centro, raio 0–24, conforme referência. KDecoration3 só controla decorações do lado servidor. Janelas CSD podem manter suas próprias bordas e controles; não forçar alterações invasivas.
- O menu contextual do aplicativo na ilha esquerda só mostra ações que o aplicativo expõe de forma suportada. Se não houver integração compatível, exibir nome/ícone e menu próprio do Orla; não sintetizar ações falsas.
- Preferências: use API/KConfig Core quando apropriado; evitar sobrescrever `kwinrc` global ou de outra sessão. Notificar/recargar por interface suportada. Isolar configuração de teste.
- Tratar plugin/efeito como potencialmente sensível a versões/ABI. Testar recompilação e carregamento após atualizações relevantes; fallback seguro de decoração (pode ser padrão do compositor exclusivamente como recuperação).

## Login e bloqueio

- Login e bloqueio são fronteiras de segurança diferentes. Nunca implementar armazenamento/verificação de senha, PIN fictício, janela sempre no topo ou mecanismo de desbloqueio do protótipo no produto.
- Login: preferir manter o gerenciador existente até a sessão estar estável. Avaliar primeiro um greeter moderno e mantido com tema QML próprio (por exemplo SDDM, se compatível sem Plasma Shell). Se não atender, avaliar greetd com cliente próprio mínimo que interage com PAM via IPC, sem criar autenticador. Escolher após provas e autorização; `modelos/greetd.toml` é contingência não pronta. Nenhum login visual KDE no produto final.
- Bloqueio: investigar a forma suportada pela versão do KWin/kscreenlocker para carregar QML próprio sem plasmashell. Confirmar pacote selecionado, aquisição do bloqueio pelo compositor, tratamento de falha do tema e caminho de recuperação confiável. Se customização não for comprovada, mantenha o bloqueio seguro da sessão anfitriã e limite a sessão experimental à janela de desenvolvimento, informe o bloqueio e não entregue sessão sem proteção. Fallback visível de emergência não é o visual padrão.
- Resultado das provas na SPEC 0010 e no ADR 0004: bloqueio pelo kscreenlocker com pacote próprio, sem plasmashell; GDM mantido e greetd com cliente próprio como destino. O ADR lista o que a sessão do Orla precisa garantir ao iniciar.
- A tela de entrada existe (SPEC 0024) e foi provada com o greetd de verdade numa máquina virtual, com a volta ao GDM (SPEC 0037). `orla-start --login` abre o KWin e ela, na conta do greeter. Ativá-la troca o gerenciador de login: num computador, pede aprovação. O roteiro está em `modelos/LEIA.md`.
- Testar senha incorreta, conta diferente, espera, PAM com prompts adicionais quando aplicável, suspensão, múltiplos monitores, hotplug, queda do greeter e falhas de renderização. A tela bloqueada deve ocultar notificações sensíveis (padrão somente aplicativo), agenda e mídia; bloqueio por inatividade 15 minutos e ao suspender. Preferências explícitas permitem opções não sensíveis conforme política.
- Não alterar PAM, habilitar autologin, desativar gerenciador existente ou modificar arquivos de sistema sem aprovação, backup/snapshot recuperável e ambiente dedicado de teste. Nunca usar senha real em mocks ou logs.

## Serviços

Priorize APIs maduras. Adaptadores em C++ fornecem estados observáveis, capacidades, erros, cancelamento e notificações. Se serviços compartilhados estiverem no barramento de sistema, usar mocks no desenvolvimento aninhado. Operações reais de baixo risco exigem aprovação explícita; mudanças globais ou perigosas exigem ambiente dedicado de teste.

| Recurso | Fonte recomendada |
|---|---|
| Wi-Fi e rede | NetworkManager D-Bus ou NetworkManagerQt se vantajosa; segredo por agente/chaveiro confiável |
| Bluetooth | BlueZ ou BluezQt; pareamento padrão e consentimento |
| Som e equalizador | PipeWire/WirePlumber, libpipewire ou wrapper mantido compatível; perfis/saídas reais; equalizador desacoplado |
| Bateria | UPower, ocultar quando inexistente |
| Energia | login1 e serviço de perfis de energia disponível; ações protegidas por polkit |
| Brilho | Backend suportado por dispositivo; não fingir controle de monitor sem capacidade |
| Inatividade e luz noturna | Recursos/protocolos suportados do KWin; consultar capacidades |
| Monitores | Interfaces de saída do KWin; retorno automático em alteração não confirmada |
| Contas | AccountsService para as contas, `hostnamed` para o nome do computador e o programa `passwd` para a própria senha (ADR 0017) |
| Mídia | MPRIS; cliente no shell (`src/services/media`), servidor em `apps/player`. Reprodução pelo Qt Multimedia com FFmpeg, só de arquivos do computador; etiquetas com a TagLib. As teclas de mídia e a pausa quando o fone sai são do shell e valem para qualquer tocador (SPEC 0034) |
| Notificações | Servidor da sessão com especificação freedesktop, histórico por usuário; não competir com servidor já existente. A lista é do shell; o aplicativo Avisos a mostra e a muda por `org.orla.Shell.Notices` (SPEC 0028) |
| Textos da pessoa | Leitura, gravação atômica e recuperação próprias em `apps/notes`, sobre `QSaveFile` e `KDirWatch` (SPEC 0029) |
| Contas | Interpretador próprio em `apps/calculator`, com GNU MPFR para a aritmética (SPEC 0030) |
| Temporizador e cronômetro | Só o momento do início nas preferências; o shell espera o fim e avisa (`src/services/countdown_bell`, SPEC 0031) |
| Hora mundial | Fusos do sistema pelo Qt e nomes das cidades pela ICU (`apps/clock`, SPEC 0031) |
| Eventos e lembretes | Arquivo iCalendar da pessoa, com a libical, em `src/calendar`. Só o aplicativo escreve; o shell acompanha o arquivo e avisa na hora (SPEC 0032) |
| Imagens da pessoa | Leitores do Qt e da `kimageformats`, com lista fechada de formatos e limites, em `src/files/picture_file`; miniaturas no padrão da freedesktop. O papel de parede próprio é uma cópia feita pelo Orla (SPEC 0033) |
| Aplicativos em segundo plano | StatusNotifierWatcher/Host próprios, no shell; somente 1 dono do nome de serviço (ADR 0013) |
| Permissões administrativas | Agente próprio no shell, com a conversa da `polkit-qt6`; polkit e PAM decidem; nenhuma escalada falsa (ADR 0013) |
| Discos removíveis | UDisks2 pelo D-Bus; nada é montado sem escolha da pessoa (ADR 0013) |
| Aplicativos instalados | Desktop entry/XDG, MIME apps, serviços como KService Core quando simplificar descoberta; tratar Exec/códigos de campo com parser maduro; nunca concatenar strings em shell |
| Chaveiro | Serviço Secret Service mantido, integrado à sessão; nunca implementar cofre neste escopo |
| Arquivos | KIO Core para lista, cópia, lixeira e tamanho, sem telas do KDE; `src/files` é a base comum dos aplicativos e do shell, que mostra a área de trabalho e a lixeira (ADR 0018). O shell atende `org.freedesktop.FileManager1`, o "mostrar na pasta" dos outros programas (SPEC 0027) |
| Busca de arquivos | Qt e serviço de indexação opcional; iniciar por busca sob demanda, sem indexar dados privados sem escolha |

## Portais

- Não construir um backend monolítico como pré-requisito da primeira sessão. Auditar backends mantidos instalados e capacidades de ScreenCast, RemoteDesktop (se necessário), Screenshot, FileChooser, OpenURI, Settings e permissões. Compartilhamento de tela deve funcionar com consentimento.
- A configuração é específica da sessão (`XDG_CURRENT_DESKTOP=Orla`), por interface; não sobrescrever preferências globais do KDE/GNOME. Usar backend compatível com KWin para captura somente após validar dependências/consentimento sem Plasma Shell. Não inventar backend inexistente nem declarar interfaces sem implementá-las.
- `resources/portal` tem a escolha por interface, com `default=none`. O `orla-portal` responde por permissão, captura, compartilhamento, aparência, avisos, "abrir com", escolha de arquivos e manter a tela acesa (ADRs 0003 e 0016, SPEC 0027). As demais interfaces ficam indisponíveis.
- Introduzir backend próprio só para interfaces específicas em que seja necessário para identidade/funcionalidade; publicar manifesto e permissões com testes. Nunca contornar sandbox/consentimento.

## Ambiente CachyOS

Inventário somente leitura primeiro: `cat /etc/os-release`, `pacman -Q` (pacotes relevantes), `kwin_wayland --version`, `kwin_wayland --help`, versão do Qt, protocolos anunciados dentro da sessão, renderizador, GPU, monitores e existência de serviços. Conferir nomes com `pacman -Si` sem sincronização parcial.

Candidatos de dependências mínimas: base-devel, cmake, ninja, qt6-base, qt6-declarative, qt6-wayland, qt6-svg, qt6-tools, kwin, kdecoration, layer-shell-qt, extra-cmake-modules, wayland-protocols, plasma-wayland-protocols. Qt Multimedia e serviços NetworkManager, BlueZ, PipeWire, WirePlumber, UPower, AccountsService, polkit, xdg-desktop-portal, UDisks2, Firefox e terminal externo entram quando necessários. Os nomes precisam ser validados na máquina; não instalar Qt WebEngine por causa de navegador descartado.

Sessão de prova em janela Wayland: conferir flags em `kwin_wayland --help`. O inicializador `tools/run-nested.sh` verifica o socket anfitrião, seleciona explicitamente o backend Wayland aninhado e usa barramento de sessão e diretórios XDG separados. Primeiro execute sem cliente para ver a janela básica, depois use um cliente de teste e, quando existir, o executável orla-shell. Consultar docs/desenvolvimento-aninhado.md. Não utilizar --replace, --drm, sudo ou TTY para desenvolvimento gráfico diário. O compositor aninhado isola parte da sessão gráfica; não constitui uma barreira completa de segurança.

Pacotes instaláveis e removíveis, com testes de atualização e rollback; não copiar arquivos manualmente para /usr. Veja `docs/qualidade-e-seguranca.md`.

## Referências técnicas (consultar a versão efetivamente instalada)

- LayerShellQt: https://github.com/KDE/layer-shell-qt
- KWin: https://develop.kde.org/docs/plasma/kwin/api/ e https://develop.kde.org/docs/plasma/kwineffect/
- Desenvolvimento aninhado: https://github.com/KDE/kwin/blob/master/CONTRIBUTING.md e https://github.com/KDE/kwin/blob/master/src/main_wayland.cpp
- KDecoration: https://zamundaaa.github.io/wayland/2024/10/29/kdecoration-api-break.html
- Protocolo de decoração: https://wayland.app/protocols/xdg-decoration-unstable-v1
- Blur: https://wayland.app/protocols/ext-background-effect-v1
- Portais: https://flatpak.github.io/xdg-desktop-portal/docs/portals.conf.html
- Qt: https://doc.qt.io/qt-6/
- greetd, caso necessário: https://man.archlinux.org/man/greetd-ipc.7
