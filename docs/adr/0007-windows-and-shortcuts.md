# ADR 0007 — Janelas e atalhos sobre o KWin original

- Estado: aceita pelo proprietário em 2026-12-23
- Data: 2026-12-23
- Origem: SPEC 0013

## Contexto

O protótipo tem moldura, encaixes com espaço entre janelas, arranjos, alternador e atalhos próprios. O KWin faz algo parecido, mas sem o espaço, sem uma prévia que se possa desenhar e com outras teclas. Modificá-lo é proibido pelas decisões do projeto.

## Decisão

| Assunto | Decisão | Motivo |
|---|---|---|
| Encaixes e arranjos | Script declarativo do KWin (`kwin/scripts/orla-windows`). O encaixe por bordas do KWin fica desligado | É a interface pública para mover janelas. O encaixe do KWin não deixa espaço entre elas |
| Regras | Um só arquivo sem dependências (`rules.mjs`), usado pelo script e pelo shell | O teste o compara com o código do protótipo, e as duas partes nunca divergem |
| Quem desenha | O shell desenha prévia, painel de arranjos, "Completar este espaço" e menu | Usa os componentes que já existem. Sem o shell, o encaixe por arraste e pelas teclas continua |
| Conversa entre os dois | Interface D-Bus `org.orla.Windows`. O script pede uma ordem e a chamada fica à espera até haver uma; é renovada a cada 15 s | O script pode chamar, mas não pode ser chamado. O shell só ouve o processo dono de `org.kde.KWin` |
| Posições pedidas | O script confere a posição por um segundo e repete o pedido até três vezes | Se o aplicativo ainda não respondeu à mudança anterior, até a de ficar ativo, o KWin devolve a janela ao lugar antigo |
| Moldura e cantos | Plugins compilados da SPEC 0006 e da ADR 0002, agora em `src/decoration` e `src/corners` | Sem mudança de decisão. A moldura também avisa o shell sobre o menu e o painel |
| Alternador | Pacote do KWin que carrega o módulo `Orla.Switcher` | O KWin decide a ordem e as teclas; o Orla só desenha |
| Atalhos | O shell dá as teclas ao abrir a primeira sessão de um perfil, pelo registro do KDE (`KGlobalAccel`), tirando-as antes de quem as tinha. Depois não mexe mais nelas | O arquivo de atalhos não aceita valores iniciais de outra pasta. O que a pessoa trocar permanece |
| Teclas com número | Calculadas pelo teclado em uso e conferidas a cada sessão | Com `Shift`, o KWin entrega o símbolo (`@`), não o número, e ele muda de um teclado para outro |
| **Esc ao arrastar** (acréscimo da SPEC 0015) | O script reconhece o arraste cancelado pela mudança de lugar que o KWin anuncia depois de `move` e `resize` terminarem | Um arraste solto não tem essa mudança. A espera fixa de 80 ms de antes errava com programas lentos |
| **Tipos das superfícies** | Papel de parede é `desktop`; barra, doca, relógio e menus são `dock` | O KWin esconde qualquer outra ao mostrar a área de trabalho, e a tela ficava preta |

## Consequências

- **Recompilar os plugins a cada atualização do KWin.** Um plugin de outra versão é recusado, e a sessão abre com a moldura padrão. O empacotamento (Etapa 8) deve tratar disso.
- **O script usa interfaces do KWin que podem mudar** sem aviso. Repetir `shell_windows_*`, `shell_menus_*` e `shell_shortcuts_*` a cada atualização.
- O shell passa a depender de KGlobalAccel e xkbcommon, e a construção, de KDecoration3 e dos cabeçalhos do KWin. KGlobalAccel traz junto a biblioteca Qt Widgets, sem uso visível.
- **Um defeito grave na moldura, nos cantos ou no alternador derruba o KWin**, porque rodam dentro dele. O código continua pequeno.
- Com `dock`, o KWin não devolve o teclado à barra quando um menu fecha. O shell cuida disso.
- Se uma ação não aceita as teclas, só ela é tentada de novo na sessão seguinte, e só se a pessoa não tiver escolhido outras.
- Em teclados nos quais um número é escrito sem `Shift` como um sinal usado em outro atalho (`AZERTY`), as áreas de trabalho ficam com a tecla.
- Uma troca de teclado com a sessão aberta só chega às teclas com número na sessão seguinte.

## Alternativas recusadas

| Alternativa | Motivo |
|---|---|
| Encaixe e blocos do próprio KWin | Sem espaço entre janelas; a prévia some a cada movimento |
| Efeito em C++ para mover janelas | Mais código dentro do compositor, sem ganho sobre o script |
| Escrever o arquivo de atalhos antes de o KWin abrir | Depende do formato interno e não cobre as ações do script, que ainda não existem nesse momento |

## Reversão

Nada foi instalado. Reverter o commit devolve a moldura e os atalhos do KWin. No perfil de desenvolvimento, as teclas dadas ficam em `.orla-dev/profile.orla/config/kglobalshortcutsrc`; `tools/run-orla.sh --reset` começa um perfil novo.

## Fontes

- Código do KWin 6.8.4: `src/layershellv1window.cpp`, `src/workspace.cpp`, `src/xdgshellwindow.cpp`, `src/tabbox/`, `src/scripting/`
- Código do KGlobalAccelD 6.8.4
