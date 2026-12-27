# SPEC 0017 — Rede e Bluetooth

- Estado: implementada e verificada em 2026-12-23, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Etapa do roteiro: 5 (Painéis e serviços reais), parte 2 de 5
- Depende de: SPECs 0012 a 0016
- ADRs relacionados: 0003, 0006 e 0010

## Problema e objetivo

O painel rápido ainda não mostra a rede nem os aparelhos. O objetivo é o Wi-Fi das capturas 06 e 13 e o Bluetooth da captura 14, com o NetworkManager e o BlueZ reais, inclusive a senha das redes e o código de pareamento.

## Escopo

**1. Wi-Fi no painel.** Quadro que liga e desliga, símbolo do sinal na barra e página com a rede atual e as redes por perto: entrar, pedir senha, sair e procurar de novo.

**2. Rede com fio.** O protótipo não tem. Aparece na barra, no quadro e nas Configurações, porque é a conexão desta máquina.

**3. Seção Wi-Fi e rede.** Suas redes, redes por perto, rede oculta, modo avião, ponto de acesso e a página de cada rede salva: entrar automaticamente, rede limitada, endereço privado, servidor de nomes, informações e esquecer.

**4. Senhas.** Campo próprio, com mostrar e esconder. O Orla responde quando o NetworkManager pede a senha de novo.

**5. Bluetooth.** Quadro, página e seção: ligar, ficar visível, procurar, parear com ou sem código, conectar, desconectar, renomear, esquecer, bateria e uso para o som.

**6. Início das Configurações:** rede e aparelhos no resumo.

**Fora do escopo**

- VPN, 802.1X (redes de empresa) e modem celular: redes desse tipo aparecem, com o aviso de que precisam de outro programa.
- Enviar arquivos por Bluetooth.
- Aviso de portal de rede aberta: parte 3, com o servidor de avisos.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Páginas do painel e seções iguais às capturas 06, 13 e 14, até 1 px | `shell_drawing` (páginas `wifi` e `bt`) e `qml_settings` (seções e páginas de rede e de aparelho): até 1 px | Atendido |
| R2 | Redes, sinal, segurança e conexão são os do serviço, e acompanham mudanças feitas por outro programa | `network` (`readsTheNetworks`, `followsOtherPrograms`, `anotherProgramMeanwhile`) e `shell_connections_changes_of_other_programs` | Atendido |
| R3 | Entrar numa rede salva, aberta, com senha e oculta; sair; esquecer | `network` (`joins*`, `leavesAndForgets`), `shell_connections_joins_with_a_password` e `_from_the_settings` | Atendido |
| R4 | Senha errada é dita à pessoa, que pode digitar outra. Cancelar não deixa rede pela metade | `network` (`asksForThePassword`, `refusedPassword`) e `shell_connections_giving_up` | Atendido |
| R5 | A senha nunca aparece em registro, linha de comando, arquivo do Orla ou propriedade lida por outro programa | Busca da senha em tudo que a sessão gravou, em `shell_connections_*` (`check_nowhere`) | Atendido |
| R6 | Aparelhos, estado e bateria são os do serviço. Procurar para sozinho e ao fechar a página | `bluetooth` (`readsTheDevices`, `searches`, `searchThatEnds`) e `shell_connections_search_ends_with_the_page` | Atendido |
| R7 | Parear sem código, com código mostrado, com código a digitar e com recusa | `bluetooth` (`pairs`, `codeThatIsShown`, `codeThatIsWritten`, `refuses`), `shell_connections_pairing` e `_refused_pairing` | Atendido |
| R8 | Só o serviço de Bluetooth e o de rede podem pedir código ou senha ao Orla | `network` (`onlyNetworkManagerMayAsk`) e `bluetooth` (`onlyBlueZMayAsk`) | Atendido |
| R9 | Modo avião desliga os dois e devolve o que estava ligado | `airplane` e `shell_connections_airplane_mode` | Atendido |
| R10 | Sem placa, sem serviço, sem permissão ou com serviço que cai e volta: o motivo aparece e nada trava | `withoutService`, `serviceComesBack`, `permission` e `failures`, `shell_connections_question_leaves_with_its_reason` e `_only_a_cable` | Atendido |
| R11 | Só com o teclado, com foco visível, nomes acessíveis e textos de 85 a 135% | `qml_quick` e `qml_settings` | Atendido |
| R12 | Nenhum teste toca na rede ou no Bluetooth da máquina | Comparação de serviços, processos, preferências, som e rede: só mudou o que o proprietário abriu | Atendido |
| R13 | `tools/check.sh` completo passando, sem resíduos | Execução em 2026-12-23 | Atendido |

## Decisões tomadas

| Assunto | Escolha | Alternativa recusada |
|---|---|---|
| Conversa com os serviços | D-Bus direto, com uma peça comum (`ObjectTree`) que acompanha os objetos de NetworkManager, BlueZ e, depois, UDisks2 | `networkmanager-qt` e `bluez-qt`: não estão instaladas. `libnm`: traz outro modelo de objetos e de memória só para um dos três |
| Senhas | Vão para o NetworkManager, que as guarda com acesso só do sistema | Cofre próprio: o projeto proíbe armazenamento de credenciais feito em casa |
| Redes salvas pelo GNOME com senha no chaveiro dele | O Orla pede a senha uma vez e a entrega ao NetworkManager | Ler o chaveiro do GNOME |
| Permissões | As que o próprio serviço dá à pessoa que está na máquina. Uma recusa é mostrada, sem tentar outro caminho | Regra própria de polkit |
| Procurar | Só com a página aberta, ou a pedido | Procurar sempre: gasta energia |
| Pergunta de senha e de código | Uma janela só, do shell, também para o que começa nas Configurações. O painel continua aberto atrás dela, como no protótipo | Uma pergunta em cada programa: duas implementações do mesmo cuidado com a senha |
| Quem pode usar uma rede nova | Só a pessoa que a adicionou | Todas as contas: exigiria a senha de administrador |
| Rede nova que falha ou é recusada | Apagada | Deixar uma rede que não funciona na lista |
| Bluetooth desligado pelo GNOME | O Orla desfaz o bloqueio do rádio ao ligar, com a permissão que a pessoa já tem | Dizer que está bloqueado e não resolver |
| Modo avião | Ligar o Wi-Fi ou o Bluetooth encerra o modo e devolve o outro, se estava ligado, como no protótipo | Manter o outro desligado |
| Ponto de acesso | Precisa de outra conexão para dividir, como um cabo. A senha só aparece a pedido | Oferecer um ponto de acesso sem internet |
| Permitir que um aparelho se conecte | `Enter` cancela por padrão. Nas outras perguntas, `Enter` só vale depois de 0,6 s | Aceitar um `Enter` que era para outra janela |

Nada precisa ser instalado.

## Riscos e recuperação

- **Cortar a rede da máquina durante um teste:** os testes usam um barramento de sistema próprio. O teste com a placa real fica pendente, para fazer com você.
- **Senha exposta:** o valor só existe no campo e na chamada ao serviço, e o campo é limpo em seguida.
- **Aparelho de pareamento falso:** o código aparece sempre com o nome do aparelho, e nada é aceito sozinho.

## Plano

1. `ObjectTree` e os serviços simulados.
2. Rede: adaptador, agente de senhas e testes.
3. Página e quadro de Wi-Fi; seção Wi-Fi e rede.
4. Bluetooth: adaptador, agente de pareamento e testes.
5. Página, quadro e seção Bluetooth; modo avião.
6. Falhas, medições e verificação completa.

## Evidências e limitações

`tools/check.sh` completo passou em 2026-12-23: três compilações, análise de C++ e QML, traduções e 190 testes em cada uma das versões de desenvolvimento, de entrega e com sanitizadores.

### Fidelidade (R1)

Mesmos dados no protótipo e no Orla. Lugar e tamanho com até 1 px de diferença: páginas do painel, seções Wi-Fi e rede e Bluetooth, página de uma rede e página de um aparelho. Diferença média de cor das páginas do painel, de 0 a 255: Wi-Fi 2,43 e Bluetooth 3,10. Capturas também conferidas no escuro, em alto contraste e com letra a 135%.

### Diferenças em relação ao protótipo

- **Rede com fio**, que o protótipo não tem: linha, quadro e símbolo de globo na barra.
- **Sem conexão**, a barra mostra o Wi-Fi cortado.
- **"Cancelar"** enquanto a conexão está em andamento.
- **"Endereço privado"** da rede em uso só muda na próxima conexão, e a página diz isso.
- **Textos que descreviam a simulação**, como o de "Rede limitada", foram reescritos.
- **Código de pareamento** em dois grupos de três algarismos.

### Problemas que os testes acharam

1. O campo de senha não tinha nome para leitores de tela. Corrigido.
2. A pergunta seguinte começava com o foco no botão de mostrar a senha. Corrigido.
3. O campo de código aceitava letras. Corrigido.
4. O botão "Endereço privado" voltava sozinho para a posição anterior. Corrigido.
5. A janela maximizada das Configurações perdia o tamanho ao ser chamada pelo painel. Corrigido.
6. O painel fechava atrás da pergunta. Corrigido.
7. Ao reabrir o painel, `Tab` começava no meio. Corrigido.
8. A pergunta se perdia se o monitor dela fosse desligado. Agora ela volta em outro.
9. "Conectado a…" aparecia com o nome da rede pedida quando outro programa conectava em outra. Agora o Orla só avisa sobre a própria tentativa (`anotherProgramMeanwhile`).

### Limitações

- Wi-Fi e Bluetooth funcionaram com o NetworkManager e o BlueZ de verdade numa máquina virtual, com rádios simulados (SPEC 0037). Falta um rádio real.

- **Nada foi testado com a placa de rede, o Bluetooth ou os aparelhos reais desta máquina.** Os testes usam NetworkManager e BlueZ simulados, num barramento próprio. A prova com os reais depende da sua autorização, porque pode interromper a rede.
- O ponto de acesso também só foi testado com o serviço simulado.
- Redes de empresa (802.1X), VPN e modem celular precisam de outro programa.
- O leitor de tela Orca foi usado nas Configurações, no menu, no painel rápido e nas Notas (SPEC 0037). Aqui, só a árvore de acessibilidade foi conferida.
