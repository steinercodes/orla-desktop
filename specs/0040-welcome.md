# SPEC 0040 — Boas-vindas e primeiros passos

- Estado: implementada em 2026-12-26, a pedido do proprietário; aguarda a revisão dele
- Data: 2026-12-26
- Etapa do roteiro: 8 (Distribuição e qualidade)
- Depende de: SPEC 0012, 0014, 0015, 0017 e 0024

## Problema e objetivo

Quem entrava no Orla pela primeira vez caía direto na área de trabalho, sem saber o que dá para escolher nem como abrir o menu. O proprietário pediu uma tela de boas-vindas "extremamente linda e elegante, com animações", que guie a pessoa pela primeira configuração.

## Escopo

Uma cena que ocupa o monitor principal: um mar na cor de destaque da pessoa, com sol de dia e lua e estrelas à noite. Sobre ela:

1. **Início.** O símbolo do Orla se desenha, e a pessoa é chamada pelo nome. "Começar" ou "Agora não".
2. **Passos**, em um painel de vidro: imagem da conta; tema e cor de destaque; estilo da área de trabalho; papel de parede; conforto (tamanho do texto, alto contraste, cursor, foco e animações); sons (SPEC 0046); rede sem fio; quatro gestos para lembrar.
3. **Fim.** A maré sobe, cobre tudo e baixa, deixando à vista a área de trabalho já do jeito escolhido.

O que se escolhe vale na hora: o mar, o painel e a área de trabalho atrás já mudam. O sol sobe um pouco a cada passo.

**Fora do escopo:** criar contas, escolher idioma, teclado e fuso (são do instalador do sistema), e contas na internet.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Aparece na primeira sessão da pessoa e, depois de concluída ou recusada, não volta sozinha | `shell_welcome_first_session`, `shell_welcome_refused_and_asked_for` | Atendido |
| R2 | Pode ser recusada no início e pulada em qualquer passo. `Esc` volta um passo e nunca a fecha por engano | os mesmos, e `qml_shell` (`welcomeByKeyboard`) | Atendido |
| R3 | Cada escolha é aplicada e guardada no momento do clique | `shell_welcome_first_session` | Atendido |
| R4 | Usa-se toda pelo teclado; um leitor de tela ouve o título do passo, o andamento e cada opção | `qml_shell` (`welcomeByKeyboard`) | Atendido |
| R5 | Os gestos são experimentados ali: as teclas, o arrasto e o botão direito marcam o que foi feito e não abrem nada por cima | `shell_welcome_moves_are_tried`, `qml_shell` (`welcomeTakesTheKeys`) | Atendido |
| R6 | Volta quando a pessoa pede, em Ajuda ou em Configurações, Sobre. A janela que estava em uso continua em uso no fim | `shell_welcome_refused_and_asked_for`, `qml_desktop` (`menus`) | Atendido |
| R7 | O passo da rede só existe com Wi-Fi e sem cabo ligado, e o dos sons, com uma saída de som | `shell_welcome_network`, `qml_shell` (`welcomeWithNetwork`) | Atendido |
| R8 | Se o monitor sai, ela continua no outro, no mesmo passo | `shell_welcome_monitor_that_goes_away` | Atendido |
| R9 | Nenhum texto cortado ou fora do lugar, com letra de 85% a 135%, de 1024 × 768 a 1440 × 900 | `qml_shell` (`welcomeFits`) | Atendido |
| R10 | Sem animações, tudo é imediato e o mar fica parado. Em alto contraste, o painel é sólido e o céu é o mais escuro | `shell_welcome_first_session`; capturas | Atendido |
| R11 | Restaurar as preferências não a traz de volta, e a cópia de preferências não fala dela | `preference_copy` (`keepsThatThePersonWasWelcomed`) | Atendido |

## Referência visual

O protótipo não tem boas-vindas. A cena parte do que ele tem: as ondas são as de `draw()` em `design/Midia.dc.html`; as cores, as de destaque, com o fundo da Mídia para a noite; os textos e botões sobre o mar, os da tela de bloqueio; o painel, o vidro e o raio do menu de aplicativos; os cartões, os mesmos das Configurações, que agora são compartilhados; os pontos do andamento, a marca do aplicativo em uso na doca. Os valores novos estão juntos em `Theme.welcome…`, com a origem. `design/` continua intocado.

## Decisões

| Tema | Decisão | Alternativa e motivo |
|---|---|---|
| Onde vive | No próprio shell, numa superfície de `LayerShellQt` acima de tudo, criada só quando é preciso e destruída no fim | Um programa à parte: abriria depois da área de trabalho, e não poderia receber as teclas da sessão nem revelar o que está atrás |
| O mar | Um shader próprio, de 5 ondas, sem texturas | Vídeo ou imagens: não acompanhariam a cor, o tema, nem o tamanho do monitor |
| Vidro do painel | O mesmo mar, desenhado outra vez já desfocado | O desfoque do KWin só alcança o que está atrás da janela, e aqui o fundo está dentro dela |
| Computador lento | Abaixo de 25 quadros por segundo, o mar passa a ser desenhado com menos pontos | Animar menos: o movimento é a graça da cena |
| Teclas da sessão | Menu, visão geral, terminal, arquivos, configurações, calendário e nova área ficam com a apresentação. Volume, brilho, captura e bloqueio continuam | Abrir coisas atrás dela confundiria |
| Modo seguro | Não aparece | Ele não guarda preferências |

## Riscos e recuperação

Ela não toca em nada além das preferências que as Configurações já mudam, e não usa privilégio. A imagem da conta segue o caminho da SPEC 0024. Se o shell cair no meio, a próxima abertura recomeça do início, com o que já foi escolhido. Contas que já usavam o Orla veem a apresentação uma vez, na primeira sessão depois da atualização.

## Evidências

Em 2026-12-26, no computador do proprietário, em sessões aninhadas:

- Capturas de todos os passos: claro e escuro em 1440 × 900; 1280 × 720 com letra a 135%; 1280 × 800 em alto contraste; 2560 × 1080 sem vidro; e os seis destaques.
- Contraste do texto branco sobre o céu: no mínimo 4,5:1 nos seis destaques, no tema claro, que é o pior caso.
- 60 quadros por segundo em 2560 × 1080 com a placa de vídeo, com 7% a 16% de um núcleo; e 60 também em 1280 × 800 sem placa, com o desenho por 4 linhas do processador. Depois que ela sai, nenhum quadro é desenhado.
- Numa máquina virtual, desde a tela de entrada do GDM até a área de trabalho (`tests/vm/test_vm.py WelcomeTest`), com 12% de um núcleo.

## Limites conhecidos

- Com letra a 135% em monitores baixos, os estilos precisam de rolagem.
- Sem suporte a shaders, no lugar do mar há uma cor lisa.
