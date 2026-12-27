# SPEC 0004 — Janelas reais

- Estado: validada pelo proprietário em 2026-12-22
- Responsável e data: Claude Code; 2026-12-22
- Etapa do roteiro: Etapa 1, prova "Janelas reais"
- Depende de: SPEC 0003 (validada) e ADR 0001 (aceito)
- ADRs relacionados: 0001

## Problema e objetivo

Provar que um programa do Orla lista e controla janelas reais do KWin aninhado, identifica corretamente cada aplicativo e que um cliente isolado não obtém esse acesso.

## Escopo e fora de escopo

- No escopo: programa descartável em `tests/window-list/`, com lista e ações; Firefox, Alacritty e o programa da SPEC 0002 como janelas reais; teste de rejeição de cliente isolado.
- Fora do escopo: dock e visual final, miniaturas, XWayland, decoração, atalhos globais e várias saídas.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Compila, passa no lint e nos testes sem nova dependência no sistema | Logs | Verificado |
| R2 | Firefox, Alacritty e o programa Qt aparecem e somem da lista ao abrir e fechar | Lista comparada com a do KWin | Verificado |
| R3 | Superfícies do próprio shell não aparecem | Teste com o programa da SPEC 0003 aberto | Verificado; 5 superfícies abertas, nenhuma listada |
| R4 | Cada janela é associada ao desktop entry real pelo identificador, nunca pelo título; sem correspondência, fica como desconhecida | Qt Test e janelas reais | Verificado |
| R5 | Focar, minimizar, restaurar, fechar e mudar de área funcionam | Estado lido do KWin após cada ação | Verificado |
| R6 | Duas janelas do mesmo aplicativo são distintas e controladas em separado | Estado lido do KWin | Verificado com duas janelas do Alacritty |
| R7 | Cliente isolado não enxerga lista de janelas, entrada sintética nem captura por Wayland | Conexão por `wp_security_context_v1` | Verificado para Wayland; D-Bus não testado |
| R8 | O perfil real do Firefox não é usado nem alterado | Perfil temporário e comparação antes/depois | Verificado; 738 itens com tamanho e data inalterados |
| R9 | Encerramento sem resíduos e GNOME intacto | Mesma comparação das specs anteriores | Verificado |

## Referência visual e estados

Prova técnica sem visual final.

## Arquitetura e capacidades

- `org_kde_plasma_window_management` v21 e `org_kde_plasma_virtual_desktop_management` v4, anunciados pelo KWin 6.8.4.
- Acesso por `KWayland::Client` 6.8.4 (LGPL-2.0-or-later), já instalado. Alternativa: gerar o cliente a partir do XML de `plasma-wayland-protocols` (0,04 MiB, não instalado). `libtaskmanager` foi descartada, por pertencer ao pacote `plasma-workspace`.
- A escolha definitiva para o produto fica para um ADR na Etapa 3; a prova isola o acesso atrás de uma interface própria, testável sem compositor.
- Identificação por `KService`, já instalado, em vez de interpretar desktop entries manualmente.

## Riscos, segurança e recuperação

- Firefox com perfil temporário em `.orla-dev/`, instância separada e página vazia. As preferências do perfil temporário bloqueiam a rede.
- Fechar e minimizar só atingem janelas da sessão aninhada; o Mutter não oferece essas interfaces.
- Retorno: encerrar a sessão aninhada e remover `tests/window-list/`.

## Plano de testes

1. Qt Test do modelo e da identificação, com janelas simuladas: ausente, duplicada, sem correspondência, removida durante uma ação.
2. Integração real automática, com o estado lido do KWin após cada ação.
3. Teste de rejeição com cliente isolado.

## Evidências e limitações

Executado em 2026-12-22, com KWin 6.8.4 em 1440 × 900.

| Verificação | Resultado |
|---|---|
| Compilação limpa e `qmllint` | Sem avisos |
| Qt Test e recusa fora da sessão aninhada | 3 de 3; 20 repetições |
| Integração com janelas reais | 8 de 8; 3 execuções com o código final |
| Clique real em "Minimizar" e "Restaurar" | Firefox minimizado e restaurado |
| Rede do Firefox | Nenhuma conexão em 20 s |
| Testes das SPECs 0001 a 0003 e pacote original | Sem regressão |
| GNOME antes e depois | Idêntico; sem processo, socket, coredump ou pasta de sessão restante |

`clang-tidy` deixou dois avisos de estilo, aceitos: parâmetros vizinhos do mesmo tipo e tamanho de um enum.

### Como reproduzir

Na raiz do projeto, com os três programas de prova compilados e o Firefox pessoal fechado:

- Testes: `python3 tests/window-list/integration/test_nested_windows.py`
- Uso manual: acrescentar `--open`; termina ao fechar a janela do KWin.

### Descobertas

1. O KWin anuncia uma janela 0,1 a 0,2 s antes de incluí-la na própria pilha de janelas. A primeira versão do teste falhou por isso e passou a esperar. A dock pode receber a janela antes de ela aparecer na tela.
2. O cliente isolado deixou de ver sete interfaces: `org_kde_plasma_window_management`, `org_kde_kwin_fake_input`, `zkde_screencast_unstable_v1`, `org_kde_plasma_activation_feedback`, `kde_lockscreen_overlay_v1`, `ext_data_control_manager_v1` e `wp_security_context_manager_v1`. É a mesma lista do código oficial.
3. Só o proxy inválido não bastou para manter o Firefox sem rede: em execuções anteriores ele abriu conexões HTTPS. Foi preciso proibir também o desvio e a conexão direta.
4. O Firefox assumiu o foco logo após abrir, cobrindo a janela que acabara de ser ativada. A causa não foi investigada.

### Adendo de 2026-12-22, após a validação

Ao repetir esta prova durante a SPEC 0005, o teste de foco falhou em cerca de 1 a cada 10 execuções:

- **O que ocorre:** nos primeiros segundos após abrir os programas, uma janela recém-restaurada pode recuperar o foco poucos milissegundos depois de outra ter sido ativada.
- **Origem:** o registro do protocolo mostra que o Firefox não pediu o foco; foi o KWin que o devolveu. A causa interna no KWin não foi determinada.
- **Alcance:** nenhuma ocorrência em 1.144 ativações com os programas abertos havia mais tempo.
- **Tratamento:** o teste espera 3 s após abrir os programas e passou em 40 de 40 execuções. O programa da prova não mudou. Reavaliar na etapa da dock.

O apoio à sessão aninhada passou para `tests/support/`, compartilhado com a SPEC 0005.

### Limitações

- A rejeição foi testada com uma conexão isolada criada pelo teste, não com um aplicativo Flatpak real. O acesso de aplicativos isolados ao D-Bus, incluindo a captura de tela, fica para a prova de portais.
- XWayland, várias saídas e janelas filhas não foram testados.
- O KWin registra "Session process has crashed" quando o teste encerra a sessão por sinal; não houve coredump.
