# Orla Desktop — instruções de engenharia

O Orla é um ambiente gráfico próprio para CachyOS, sobre KWin/Wayland, Qt 6/QML e C++. O design aprovado é a especificação. Recrie fielmente em componentes nativos, **sem redesenhar**. Não é um tema do KDE Plasma, nem um projeto web.

## Ordem de autoridade

1. Decisões de produto e segurança nesta revisão, em `docs/arquitetura.md`, `docs/aplicativos.md`, `docs/qualidade-e-seguranca.md`, `docs/engenharia-e-testes.md`, `docs/desenvolvimento-aninhado.md` e `dados/native-profile.json`.
2. Referência visual: `referencias/`, `design/` e dados originais. Capturas com conteúdo fictício servem para comparar composição, nunca como fonte de estado real.
3. `qml/Orla/` é uma base de tokens inicial; se divergir do CSS, corrija e registre a diferença. Nenhuma API ou modelo de sessão está validado no CachyOS alvo até cumprir as provas.

Em caso de conflito, preserve a aparência e os comportamentos aprovados, exceto as exceções explícitas de privacidade, segurança e escopo. Se a reprodução fiel exigir alteração do KWin ou expor risco não tratado, registre o bloqueio, apresente alternativas e aguarde decisão.

## O que pode e não pode

- KWin original; sem fork, patch, substituir binário ou modificar a sessão em uso.
- Não use `plasmashell`, plasmoides, Breeze ou Kirigami como identidade visual do Orla. A instalação transitiva de bibliotecas KDE não é um problema.
- Use LayerShellQt para superfícies. Reaproveite bibliotecas não visuais de infraestrutura KDE/Qt e serviços freedesktop quando reduzirem riscos, respeitando licenças e a matriz em `docs/arquitetura.md`. Não reimplemente protocolo, parser ou serviço maduro por mero purismo.
- Todos os componentes visíveis do Orla seguem o design original. Aplicativos externos podem ter conteúdo interno e decoração próprios; não tente forçar uma interface que eles não suportam.
- Nove aplicativos próprios: Configurações, Arquivos, Avisos, Notas, Calculadora, Relógio, Calendário, Galeria e Mídia. **Não desenvolver navegador ou terminal.** Slots correspondentes usam aplicativos externos instalados. Firefox é a opção proposta para o navegador, Alacritty para terminal, com seleção de padrão em Configurações.
- HTML é referência histórica executável; não porta nem embute em Qt WebEngine. Nenhum Qt WebEngine, motor de navegador ou interpretador de terminal entra no escopo nativo para substituir esses aplicativos.
- Todo código novo, inclusive identificadores, classes, comentários, testes, scripts e mensagens técnicas internas, em inglês. Texto de UI traduzível em português brasileiro (recurso de tradução separado), documentação e mensagens ao desenvolvedor humano em PT-BR. Dados históricos e protótipo original permanecem intocados.

## Onde está cada coisa

| Pasta | Uso |
|---|---|
| `design/` | Referência histórica executável de medidas, estados e comportamentos |
| `referencias/` | 33 capturas de 1440 × 900, alvo visual; 25 e 32 são referências históricas de aplicativos fora de escopo |
| `qml/Orla/` | `Theme.qml`, `Icon.qml`, `IconPaths.qml` — base de tokens e símbolos |
| `dados/` | Dados originais e `native-profile.json`, que separa prioridades nativas de simulação |
| `design/img/`, `design/fontes/` | Recursos visuais originais; conferir procedência antes de distribuir; obter arquivos de fonte nativos compatíveis com Qt |
| `docs/` | Arquitetura, roteiro, escopo, qualidade, mapa, revisão e licenças |
| `modelos/` | Exemplos de sessão e integrações, não instaladores |
| `tools/` | Inicializador KWin aninhado, verificações e testes do pacote |

Protótipo local: `python3 -m http.server 4173 --bind 127.0.0.1 -d design`, depois http://127.0.0.1:4173. Senha exclusivamente demonstrativa: 1234. Não inserir dados reais.

Amostra QML (quando Qt 6 compatível estiver instalado): `qml -I qml qml/Sample.qml` (o executável pode ter outro nome).

## Regras de fidelidade visual

1. Nenhum valor visual arbitrário. Cor, dimensões, fonte, sombra e duração devem vir de `Theme`; se faltar um token, rastreie sua origem em `design/orla-kit.css`, `design/orla-core.js`, estilos ou marcação e documente.
2. Antes de criar cada componente, compare a captura e a implementação HTML de repouso, foco, hover, pressionado, selecionado, desligado, vazio e erro.
3. Preserve Ilhas como padrão, seis estilos, seis destaques, dock, logotipo, ícones e a aparência clara/escura. Vidro 62 conserva o visual aprovado; existe opção de desligar completamente (0), e fallback sólido em alto contraste, economia ou falta de capacidade. Não modifique o padrão para sólido silenciosamente.
4. Depois de criar, capture a tela em 1440 × 900, escala 1, no estado equivalente, compare lado a lado e corrija desvios não autorizados. Teste também 1280 × 800, 1920 × 1080, 2560 × 1080 (ultrawide) e escalas HiDPI.
5. Controles próprios sobre QtQuick.Templates quando pertinente. Nenhum tema ou componente visual de Plasma/Breeze/Kirigami nos componentes do Orla.
6. Textos de interface em PT-BR, via `qsTr`/traduções onde aplicável. Sem emojis decorativos. Respeite `Theme.motionEnabled`, `Theme.highContrast` e `Theme.powerSaving`. Exija foco visível, acesso por teclado e nomes acessíveis.
7. Não use as janelas fictícias de navegador ou terminal como metas de implementação. Preserve os slots e ícones genéricos na dock, que abrem aplicativos externos reais.
8. Não confunda fidelidade com repetir bugs: contraste, hit targets, recuperação, bloqueio e ausência de serviços têm prioridade, mantendo a identidade e a geometria tanto quanto possível.

## Conversão de CSS para QML

| No protótipo | No QML |
|---|---|
| Tamanho em px | `font.pixelSize` |
| Peso 550 | `font.weight` conforme Qt 6/arquivo de fonte, confirmar por renderização |
| Espaçamento -.025em | `font.letterSpacing: -0.025 * font.pixelSize` |
| Altura de linha 1.45 | `lineHeight: 1.45`, calibrar pela captura |
| Sombras em camadas | `RectangularShadow` se suportada, calibrar pela captura |
| Desfoque atrás da superfície | Capacidade real do KWin; não confundir com `MultiEffect` de itens da mesma cena |
| Curva de movimento | `Easing.BezierSpline` e `Theme.easingCurve` |
| Texto cortado | `elide: Text.ElideRight` |
| Algarismos tabulares | `font.features` se suportada |

## O que deve ser real

Não simule hardware, arquivos, serviços, sessão, senha ou permissões no produto. Quando um serviço estiver indisponível, exiba estado indisponível e motivo; permita funcionamento degradado. Dados simulados só em testes, com rótulo apropriado. Não porte senha 1234, trava visual, armazenamento de credenciais no navegador ou ações para burlar autenticação. O bloqueio é uma fronteira de segurança; não é uma janela comum.

## Modo de trabalho

- C++ para modelos e serviços; QML para visual. Adaptadores estreitos, interfaces testáveis, sem APIs privadas salvo decisão expressa e prova de necessidade.
- A política de engenharia, testes obrigatórios, critérios de aceite e Definition of Done em `docs/engenharia-e-testes.md` e `docs/qualidade-e-seguranca.md` aplica-se a toda implementação e correção. Use CMake, `qt_add_qml_module`, `qmllint`, Qt Test e Qt Quick Test; testes de integração reais são distintos de mocks. Configure CI local/remoto quando houver repositório. Não declare concluído com testes falhando, não executados sem justificativa ou sem evidências.
- Desenvolva diretamente no CachyOS em uso, em KWin aninhado: primeiro inventário e depois `tools/run-nested.sh` sem shell, seguido de cliente de teste e Orla à medida que existir. Use barramento de sessão próprio e diretórios XDG separados. Nunca substitua a sessão atual. Veja `docs/desenvolvimento-aninhado.md`. Para serviços de sistema, mocks/dados de teste por padrão; ações reais de baixo risco só após consentimento. Login, bloqueio real, energia, discos e mudanças globais exigem ambiente dedicado e aprovação; se não disponível, mantenha como pendentes. Nenhuma VM obrigatória.
- Confirme versões, pacotes, protocolos, permissões e flags na instalação real. Não atualize parcialmente Arch/CachyOS, não fixe binários incompatíveis com o sistema.
- Não execute comandos privilegiados, troque gerenciador de login, altere configurações da máquina ou avance de etapa sem aprovação. Apresente plano, testes, evidências e retorno seguro.
- Priorize primeira sessão mínima utilizável. Preserve o escopo final dos nove aplicativos; implemente um de cada vez.

Primeira ação obrigatória: inventário somente leitura e plano das provas de risco de `docs/roteiro.md`. Após aprovação do plano, a primeira execução gráfica é levantar uma janela KWin aninhada vazia. Não crie ou substitua sessão do sistema, não instale dependências nem comece o shell completo sem aprovação.
