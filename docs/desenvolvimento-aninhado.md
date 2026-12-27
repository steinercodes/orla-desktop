# Desenvolvimento diário — KWin aninhado

## Objetivo

Desenvolver diretamente no CachyOS da máquina de trabalho, mantendo KDE Plasma ou GNOME como sessão anfitriã. Uma segunda instância de KWin funciona como compositor Wayland dentro de uma janela da sessão existente. Nesta janela, o Orla nasce vazio e evolui progressivamente, sem Plasma Shell.

A primeira execução deve mostrar apenas KWin, normalmente uma superfície vazia/escura. Não iniciar o desenvolvimento do dock, launcher, aplicativos ou efeitos antes de demonstrar abertura e encerramento seguro da janela.

## Etapa 0 — inventário somente leitura

No terminal da sessão anfitriã Wayland:

```bash
printf '%s\n' "$XDG_SESSION_TYPE" "$XDG_CURRENT_DESKTOP" "$WAYLAND_DISPLAY"
command -v kwin_wayland
command -v dbus-run-session
kwin_wayland --version
kwin_wayland --help
```

Se KWin ou outra dependência não existir, registrar a versão disponível e apresentar plano de instalação ao usuário. Não instalar ou atualizar automaticamente. Mesmo no GNOME, não é necessário substituir Mutter pelo KWin no host.

## Etapa 1 — janela vazia

Na raiz do pacote, depois de aprovar o inventário e conferir o script:

```bash
bash tools/run-nested.sh --check
bash tools/run-nested.sh
```

O primeiro comando verifica a sessão Wayland, os comandos existentes, o socket e as flags anunciadas pela versão instalada, mas não inicia KWin. O segundo inicia KWin aninhado em 1440×900, com conexão explícita ao compositor anfitrião, nome de socket exclusivo, barramento D-Bus de sessão separado e pastas de configuração, dados, cache e estado próprias dentro de .orla-dev/. O tamanho pode ser ajustado:

```bash
bash tools/run-nested.sh --width 1280 --height 800
bash tools/run-nested.sh --width 2560 --height 1080
```

Rodar apenas uma instância de cada vez durante a prova inicial. Fechar a janela ou pressionar Ctrl+C no terminal que a iniciou; não usar killall ou pkill por nome. Verificar que o compositor anfitrião, janelas, configuração e atalhos seguem funcionando. Se houver erro, guardar logs sanitizados e interromper a etapa. Se uma flag obrigatória não existir, revisar a versão, não retirar os controles para forçar a execução.

Critérios de aceite: janela visível, conexão ao Wayland anfitrião, sessão atual preservada, encerramento e nova abertura sem conflito. Registrar versão de KWin, GPU/driver, sessão, resolução, evidências e falhas.

## Etapa 2 — cliente de prova e evolução

Criar e compilar um cliente Qt/QML mínimo, com testes, sem instalar no sistema. Após revisão e aprovação, iniciar junto ao KWin usando caminho absoluto do executável:

```bash
bash tools/run-nested.sh --client /caminho/absoluto/ao/cliente-de-teste
```

O caminho acima é ilustrativo; substituir pelo executável existente, confiável, sem espaços. O script verifica suporte a --exit-with-session. O cliente deve usar a sessão aninhada e não forçar o socket do host. Testar foco, input, redimensionamento e encerramento. Evoluir para o executável orla-shell quando estiver disponível. Reiniciar a janela/cliente após builds ou alterações em componentes e registrar resultados; usar mocks de serviços. Não usar sessão Plasma na instância aninhada.

## Etapa 3 — sessão do Orla

Depois de construir a configuração `release`, que é tão rápida quanto um Orla instalado:

```bash
bash tools/run-orla.sh                              # 1440×900
bash tools/run-orla.sh --width 1920 --height 1080
bash tools/run-orla.sh --outputs 2                  # dois monitores simulados, cada um numa janela
bash tools/run-orla.sh --reset                      # recomeçar com preferências novas
bash tools/run-orla.sh --debug                      # os programas de build/dev, mais lentos e com verificações internas
```

Preferências, pasta pessoal e dados dos aplicativos abertos ali ficam em `.orla-dev/profile.orla` e valem para a próxima vez. `--reset` guarda uma cópia do perfil anterior em `.orla-dev/profile.orla.old`, substituindo a que houver.

**Som, rede e aparelhos:** a sessão usa um servidor de som próprio e um NetworkManager e um BlueZ simulados, com redes e aparelhos inventados. Nada se ouve e nada muda na máquina. A senha das redes simuladas está em `tests/support/fake_network.py`.

Com `--host-services`, o Orla passa a usar os serviços da máquina. O volume, a rede e os aparelhos escolhidos nele são os dela: sair da rede ali tira a máquina da rede.

```bash
bash tools/run-orla.sh --host-services
```

**Tecla Meta:** o GNOME fica com ela. Pressione **Ctrl direito** com o ponteiro dentro da janela do Orla para que ela receba todas as teclas, e de novo para devolvê-las.

**Depois de atualizar o KWin:** construa o projeto de novo. A moldura, os cantos e o alternador só valem para a versão com que foram compilados. Sem isso, a sessão abre com a moldura padrão do KWin.

O que a sessão pede ao KWin está em `resources/session/kwinrc` e chega a ele por `--defaults` de `run-nested.sh`: são valores iniciais, e uma preferência gravada no perfil vence. As opções `--plugin-path`, `--data-path` e `--qml-path` apontam para `build/dev`, e `--global-shortcuts` liga os atalhos. Nada é instalado.

Os programas dessa sessão usam a sua pasta pessoal: a área de trabalho, a lixeira e os arquivos são os de verdade. Com `--private-home`, eles ganham uma pasta só da sessão, vazia. Os testes usam sempre uma assim.

Os aplicativos são os instalados na máquina e não ficam confinados: usam a rede e alcançam os arquivos do usuário. A pasta pessoal separada evita misturar configurações, não protege dados. Para sair, usar **Sair** no menu do Orla ou fechar a janela.

## Limites e segurança

A janela não é uma máquina virtual nem uma sandbox: UID, home, dispositivos, GPU e diversos recursos continuam compartilhados. O som e o barramento de sistema dos programas são trocados por endereços próprios (`--services`), mas isso é só uma variável de ambiente, e não uma barreira: um programa que procure os da máquina os encontra. O KWin lê o desenho do teclado no barramento da máquina. Os programas podem acessar recursos do usuário se programados para isso.

Não testar login/PAM, bloqueio seguro, desligamento, suspensão, alterações de discos, permissões, configurações globais ou substituição do gerenciador de sessão nessa janela. Para esses requisitos, é necessário um ambiente dedicado e recuperável (por exemplo, outra instalação de teste), com aprovação. Desde 2026-12-24 esse ambiente existe: uma máquina virtual montada sem privilégios, em `tests/vm` (SPEC 0037), pedida pelo proprietário. O que ela não tem, como a placa NVIDIA e os rádios de verdade, continua pendente. Jamais considerar bloqueio visual ou mock como recurso de segurança real.

Exceção aprovada em 2026-12-22, só para a SPEC 0010: o laboratório isolado de `tests/session-lock/lab/`, com conta, PAM e `logind` de teste. Não executar `kscreenlocker_greet` fora dele, nem com `--testing`: esse modo usa o PAM real, e três senhas erradas travam a conta.

Não usar sudo, --replace, --drm, killall, mudar a sessão de login, editar o kwinrc compartilhado ou arrancar um compositor direto no hardware no fluxo diário. O host continua sendo responsável pelo bloqueio. O script desabilita lockscreen e, sem `--global-shortcuts`, os atalhos globais na instância de desenvolvimento; isso não garante que atalhos do anfitrião não capturem teclas. Validar input e comportamento com a versão instalada. Não usar a janela como sessão segura de trabalho cotidiano.

Nunca executar `kwin_wayland_wrapper` no barramento da máquina, nem com `--help`: ele publica o próprio `WAYLAND_DISPLAY` para a sessão inteira, e os programas ativados depois não acham a tela. Aconteceu em 2026-12-23, por poucos minutos, e foi desfeito com `dbus-update-activation-environment --systemd WAYLAND_DISPLAY=wayland-0`. O mesmo vale para qualquer programa que inicie uma sessão: só com barramento próprio.

## Testar como se estivesse instalado

`ctest --preset dev -R "^(install|session_)"` instala o Orla em `build/dev/tests/session/stage` e abre uma sessão por `orla-start`, como faria o login. O `bwrap` põe essa pasta como uma camada só de leitura sobre `/usr`, visível apenas para os programas do teste. Eles têm pasta pessoal, rede, barramento e systemd próprios, sem o barramento do sistema, sem monitor e sem bloqueio. Só ali o `kwin_wayland_wrapper` pode ser executado. Se um arquivo passar a ser instalado, acrescente-o a `tests/session/installed_files.txt`.

Os diretórios .orla-dev/ não são versionados. Conservar apenas enquanto úteis para investigação; não remover automaticamente dados sem conferir conteúdo e processos em execução.

## Referências oficiais

- KWin, instruções de desenvolvimento e D-Bus isolado: https://github.com/KDE/kwin/blob/master/CONTRIBUTING.md
- KWin, opções da linha de comando: https://github.com/KDE/kwin/blob/master/src/main_wayland.cpp

A execução em CachyOS real depende do inventário e da versão instalada. O inicializador tem testes com comandos falsos; eles não substituem a primeira validação gráfica manual.
