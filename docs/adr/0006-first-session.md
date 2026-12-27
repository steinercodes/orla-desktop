# ADR 0006 — Estrutura da primeira sessão

- Estado: aceita pelo proprietário em 2026-12-23
- Data: 2026-12-22
- Origem: SPEC 0012

## Contexto

As provas da Etapa 1 mostraram cada recurso do KWin em separado. A primeira sessão junta barra, doca, menus, papel de parede e aplicativos reais, e precisa sobreviver a uma queda do próprio shell.

## Decisão

| Assunto | Decisão | Motivo |
|---|---|---|
| Processos | `orla-session` (supervisor pequeno, sem interface) abre `orla-shell` e o reabre se cair | O KWin aninhado termina junto com o programa que iniciou. Sem supervisor, uma queda do shell fecharia os aplicativos |
| Quedas repetidas | A terceira seguida abre o modo seguro: preferências padrão, sem vidro, sem gravar nada. A partir da sexta, uma tentativa a cada 30 s | Uma preferência ou um efeito com defeito não pode impedir a entrada na sessão |
| Janelas e áreas de trabalho | `KWayland::Client`, num único adaptador (`src/compositor/kwin_workspace.cpp`), atrás da interface `Workspace` | Continuação da ADR 0001. O resto do código e os testes não dependem do KWin |
| Área útil | Uma superfície invisível de reserva por borda, sem placa de vídeo (SPEC 0036). A barra e a doca visíveis não reservam nada | Área exata nos seis estilos, e troca ao vivo sem somar margens |
| **Menus** | Uma superfície `layer-shell` reaproveitada, que cobre o monitor e recebe o teclado. Não são popups | O KWin mantém popups dentro da área útil, já descontada a reserva da barra e da doca. Os menus saíam cortados ou deslocados |
| Outros monitores | Enquanto há menu aberto, uma superfície transparente em cada um dos demais | Sem ela, um clique em outro monitor não fechava o menu |
| Vidro | Pedido pelo KWindowSystem. O protocolo padrão `ext-background-effect-v1` informa, ao vivo, se há desfoque; sem ele, tudo fica sólido | Já provado na SPEC 0005 |
| Sombra do vidro | Shader próprio, que desenha só fora da superfície | A sombra do Qt também fica atrás dela e escurecia o vidro. Em CSS isso não acontece. De quebra, evita a perda de memória registrada na ADR 0005 |
| Abrir aplicativos | KService acha os programas, o KIO só interpreta `Exec`, e o processo é iniciado diretamente, desligado do shell | O restante do KIO traria interface, terminal e pedido de senha do KDE. Um `Exec` com caracteres de shell fora de aspas é recusado, porque o KIO o entregaria a `/bin/sh` |
| Comandos | Interface D-Bus `org.orla.Shell` com cinco ações sem parâmetros | É o que os atalhos da Etapa 4 vão chamar |
| Interface | Biblioteca separada dos programas (`Orla.Shell`) | Os testes usam as mesmas peças que a pessoa vê |

## Consequências

- **O shell depende de interfaces do KWin que podem mudar** (janelas, áreas de trabalho). Repetir os testes de sessão a cada atualização do KWin.
- KIO, KService, KWindowSystem, KWayland, LayerShellQt e libkscreen passam a ser dependências diretas. Só bibliotecas; nenhum componente visual do Plasma.
- O shell é recusado com mensagem num compositor sem `layer-shell`, como o do GNOME. Não há como abri-lo por engano na sessão atual.
- **Programas abertos pertencem à sessão, não ao shell.** Cada um tem um grupo próprio no systemd (`app-orla-NOME-PID.scope`, em `src/launcher/own_group`). Se o shell cair ou reiniciar, eles continuam, e os portais sabem de quem é um pedido.
- Um shell travado, sem cair, não é reaberto. Falta um vigia, previsto para a Etapa 6.
- O compilador QML do Qt 6.12.1 falha com enumerações de tipo menor (`enum class … : std::uint8_t`) em classes QML. Elas usam o tipo padrão.

## Reversão

Nada foi instalado. Reverter o commit remove o shell e o supervisor. As preferências da sessão de desenvolvimento ficam em `.orla-dev/profile.orla`, que pode ser apagado.
