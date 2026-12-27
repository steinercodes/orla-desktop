# ADR 0009 — Visão geral

- Estado: opção A aprovada pelo proprietário em 2026-12-23; os detalhes foram decididos na implementação, sob a autorização de seguir até o fim
- Data: 2026-12-23
- Origem: SPEC 0015

## Contexto

A visão geral mostra as janelas reais em tamanho menor, entre a barra e a doca, que continuam funcionando. No Wayland, um programa comum não recebe o conteúdo das janelas dos outros. Só o KWin pode desenhá-las.

## Decisão

| Assunto | Decisão | Motivo |
|---|---|---|
| Quem desenha | O shell desenha fundo, faixa de áreas, títulos e botões | Os componentes, o teclado e a acessibilidade já existem, e a barra e a doca continuam reais |
| Quem move as janelas | Um efeito compilado do KWin (`src/overview`) reduz e anima as janelas nos lugares pedidos | As janelas continuam ao vivo, com moldura e cantos. Sua posição real nunca muda |
| Quem decide os lugares | O shell, com a conta do protótipo (`overview_layout`) | O teste compara o resultado com o código do protótipo |
| Conversa | Interface D-Bus `org.orla.Overview`, com três chamadas: mostrar, arrastar e esconder | O efeito só atende o processo dono de `org.orla.Shell`. Se ele sai do barramento, tudo volta ao lugar |
| Entrada | Uma superfície do shell sobre as janelas recebe ponteiro e teclado | Nenhum clique ou tecla chega às janelas |
| Troca de área com a visão geral aberta | O efeito se declara dono da tela (`setActiveFullScreenEffect`) | Sem isso, o KWin desliza as janelas enquanto os títulos ficam parados |
| Miniaturas nítidas | O efeito suaviza a imagem das janelas muito reduzidas | O KWin reduz sem suavizar, e o texto miúdo ficava quebrado |
| Arranjos | A mesma ordem do menu Janela, agora com o monitor | O resultado é igual nos dois caminhos |
| Texto branco sobre o papel de parede | Sombra escura e suave atrás do texto, a dos ícones da área de trabalho do protótipo | Sem ela, o contraste fica entre 2,4 e 3,5:1 em papéis claros; o exigido é 4,5:1 |

## Consequências

- **Mais um plugin a recompilar a cada atualização do KWin**, como a moldura e os cantos. Se for recusado, a visão geral avisa o motivo e não abre; o resto da sessão continua.
- **Um defeito grave no efeito derruba o KWin.** O código é pequeno e não lê conteúdo nem toma decisões.
- O efeito usa cabeçalhos do KWin, sob GPL-2.0 ou posterior. A licença do plugin precisa ser compatível, o que será conferido no empacotamento (Etapa 8).
- Outro efeito de tela cheia do KWin não roda enquanto a visão geral está aberta.
- **O efeito roda no mesmo processo que mostra o bloqueio.** Por isso fecha sozinho antes de a tela bloquear, recusa abrir enquanto ela está bloqueada e nunca esconde a janela do bloqueio (acréscimo de 2026-12-24).

## Alternativas recusadas

| Alternativa | Motivo |
|---|---|
| Efeito QML dentro do KWin (`SceneEffect`) | Ele captura a tela inteira: barra e doca virariam imagens, ou teriam de ser refeitas ali. Uma falha na interface poderia derrubar o KWin |
| Efeito em script | Não recebe informação do shell |
| Miniaturas por captura de tela | Exigiria outra permissão, com cópias do conteúdo das janelas fora do KWin |

## Reversão

Nada foi instalado. Reverter o commit remove o efeito, o botão, o atalho e a entrada do menu. Num perfil que já abriu esta versão, `Meta+Q` fica registrado sem ação até `tools/run-orla.sh --reset`.

## Fontes

- Código do KWin 6.8.4: `src/effect/`, `src/plugins/slide/`, `src/plugins/blur/`, `src/plugins/overview/`
