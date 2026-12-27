# SPEC 0037 — Prova em máquina virtual

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-24
- Etapa do roteiro: 6 (login, bloqueio e portais) e 8 (Distribuição e qualidade)
- Depende de: SPEC 0019 a 0024 e 0035
- ADRs relacionados: 0004, 0012, 0013, 0015, 0017, 0019

## Problema e objetivo

O Orla só rodou em janelas e numa cópia do sistema. Entrada com senha, bloqueio com autenticação real, suspensão, desligamento, discos, redes e instalação nunca aconteceram de verdade, porque exigem um ambiente dedicado. A máquina virtual é esse ambiente: tudo é real lá dentro, e nada disso alcança o computador do proprietário.

## Escopo

1. **A máquina**, montada sem privilégios a partir dos repositórios do sistema, com GNOME e GDM, em português.
2. **As provas** do que faltava, com o pacote instalado pelo `pacman`.
3. **A correção** do que elas mostrarem.

**Fora do escopo:** o que depende de aparelho físico (rádio Bluetooth e Wi-Fi reais, brilho, placa NVIDIA, sensor de tampa) e instalar no computador do proprietário.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | A máquina é montada sem privilégios e não alcança pasta pessoal, barramentos ou discos do computador | `tests/vm/make_disk.sh`, `tests/vm/README.md`; comparação antes e depois | Atendido |
| R2 | O pacote instala com `pacman`. "Orla" aparece na tela de entrada ao lado de GNOME, que continua funcionando | `InstallTest`; imagem da lista do GDM | Atendido |
| R3 | A pessoa entra pelo GDM com a senha dela, e a sessão, os nove aplicativos e os serviços abrem sem erro | `SessionTest` | Atendido |
| R4 | O bloqueio recusa a senha errada, aceita a certa e cobre tudo, inclusive com a visão geral aberta. Encerrar a tela de bloqueio não abre a sessão | `LockTest` | Atendido |
| R5 | A suspensão bloqueia antes, e a volta mostra o bloqueio | `SleepTest` | Atendido |
| R6 | Sair, reiniciar, desligar e o botão de energia fazem o que dizem | `EndTest`, `SessionTest` | Atendido |
| R7 | A entrada do Orla pelo greetd recusa e aceita senhas de verdade, abre a sessão, lembra quem entrou, e a volta ao GDM funciona | `LoginTest` | Atendido |
| R8 | Trocar a própria senha, criar uma conta e trocar de conta funcionam, com a autorização do sistema | `AccountTest`, `LockTest` | Atendido |
| R9 | Um pendrive aparece, abre, recebe arquivos e é retirado com segurança | `DiscTest`; ejeção feita à mão | Atendido |
| R10 | Entrar numa rede Wi-Fi com senha, errar a senha, perder a rede e voltar a ela | `NetworkTest` | Atendido |
| R11 | Mudar a resolução, desistir da mudança e ligar um segundo monitor | `SessionTest`; resolução feita à mão e em `shell_displays` | Atendido |
| R12 | O Firefox e um Flatpak de verdade abrem arquivos pela janela do Orla | `ProgramsTest`; Flatpak feito à mão | Atendido |
| R13 | Remover o pacote deixa o sistema como estava e não toca nos arquivos da pessoa | `InstallTest` | Atendido |

"Feito à mão" quer dizer: por um roteiro na máquina virtual em 2026-12-24, com imagens conferidas, mas sem um teste que o repita.

## Decisões

| Tema | Decisão | Motivo |
|---|---|---|
| Programa | QEMU com KVM, já instalado. As partes que faltavam para a placa acelerada são baixadas para `build/vm/modules` | Nada é instalado no computador, e nenhum serviço é ligado |
| Disco | Um sistema montado por `pacstrap` numa pasta, num espaço de usuário sem privilégios, e gravado por `mkfs.ext4 -d` | Usa os mesmos repositórios e versões do computador, e pode ser refeito por um comando |
| Sistema | CachyOS com GNOME, GDM, greetd desligado, Firefox e Flatpak, em português, com teclado ABNT2 | É a situação de quem acrescenta o Orla a um computador em uso |
| Contas | `pessoa`, administradora, e `visita` | Senhas inventadas e com acento, que só existem ali |
| Como o teste vê e age | Tela por VNC, teclado e ponteiro pelo QEMU, e comandos por uma chave própria | A sessão não sabe que está sendo testada. Nada do Orla foi feito para o teste |
| Onde clicar | Pelos nomes que o leitor de tela encontra | O teste não depende de coordenadas, e prova a acessibilidade junto |
| Cada classe | Uma máquina própria, sobre um disco que se descarta | Uma prova não altera a outra |
| Verificação completa | Não inclui estes testes | Precisa de um disco de 16 GB fora do repositório |

## Arquitetura

| Arquivo | Papel |
|---|---|
| `tests/vm/make_disk.sh` | Monta o disco a partir de `packages.txt` e `configure.sh` |
| `tests/vm/machine.py` | A máquina: ligar, ver, digitar, apontar e desligar |
| `tests/vm/person.py` | A pessoa: entrar, abrir programas, bloquear, achar um botão pelo nome |
| `tests/vm/reader.py` | Roda dentro da máquina e lista o que um leitor de tela encontra |
| `tests/vm/test_vm.py` | As provas, por assunto |

## Evidências

Ambiente da máquina: kernel 7.4.0, systemd 263, KWin 6.8.4 (compilação 3.1, mais nova que a do computador), Qt 6.12.1, GDM e GNOME 51, greetd, BlueZ, Firefox 162 e Flatpak 1.18.

Em 2026-12-24, os 22 testes de `tests/vm/test_vm.py` passaram com o pacote que `tools/check.sh` montou, em três máquinas ao mesmo tempo: 200, 270 e 198 segundos. O disco também foi refeito do zero por `make_disk.sh`, e um dos testes passou nele.

### O que funciona no sistema real

- **Entrada pelo GDM**, com senha acentuada. O Orla aparece ao lado do GNOME, que continua abrindo antes e depois.
- **Bloqueio** com a senha do sistema: senha errada recusada, visão geral aberta coberta, atalhos sem efeito. Matar o programa que desenha o bloqueio não abre a sessão: ele volta, ainda bloqueado.
- **Suspensão**: a tela já está bloqueada quando o computador dorme, e continua assim na volta.
- **Reiniciar, desligar e botão de energia**, que pergunta antes.
- **greetd com a tela do Orla**: recusa, aceita, lembra a última conta e a sessão, e a volta ao GDM pelo roteiro de `modelos/LEIA.md`.
- **Contas**: troca da própria senha, conta nova com autorização de administrador, e duas sessões do Orla abertas ao mesmo tempo. Ao voltar, o teclado está na janela em que estava.
- **Discos**: pendrives FAT e NTFS, cópia, ejeção recusada com arquivo em uso, retirada sem aviso e disco sem formato. Um NTFS que não aceita escrita abre só para leitura, e o Orla diz isso.
- **Wi-Fi** entre dois rádios simulados pelo kernel: senha errada, senha certa, queda e retorno. O arquivo da rede só pode ser lido pelo administrador.
- **Bluetooth** com o BlueZ de verdade e rádios emulados: parear com confirmação do código, pedido de permissão, som indo para o aparelho e adaptador retirado.
- **Bateria** simulada pelo kernel, com os avisos de carga baixa.
- **Monitores**: o segundo entra e sai com janelas abertas, e a resolução volta sozinha se ninguém confirmar.
- **Firefox**: salvar e enviar arquivos pela janela do Orla, compartilhar a tela com o aviso e o "Encerrar", avisos de páginas, modo escuro e cor de destaque.
- **Flatpak** (Editor de Texto do GNOME): aparece no menu, abre e salva de dentro da sandbox e acompanha o modo escuro.
- **Leitor de tela Orca**: lê Configurações, menu, resultados da busca, painel rápido, janelas de pergunta e notas.
- **Instalar, atualizar com a sessão aberta e remover**: `/usr` e `/etc` voltam a ser iguais aos de antes, arquivo por arquivo, e a pasta da pessoa não muda.
- Nenhuma senha usada apareceu no registro do sistema.

### O que estava errado e foi corrigido

Nada disto aparecia nas janelas aninhadas.

| O que se via | Causa | Correção |
|---|---|---|
| A moldura ignorava tema, destaque e estilo da pessoa na sessão instalada | O KWin tem uma pasta de preferências só dele, e a moldura é desenhada ali | Um atalho leva às preferências da pessoa (`SessionEnvironment::makeCompositorConfig`) |
| O ícone de um programa instalado com a sessão aberta não aparecia | O Qt guarda a lista de pastas de ícones do início | A lista é refeita quando os programas mudam (`IconProvider::lookAgain`) |
| Um disco que só aceita leitura não abria | O Orla só pedia escrita | Tenta de novo para leitura, e avisa |
| "Nada deste tipo aqui" numa pasta vazia, com "Todos os arquivos" escolhido | O filtro que aceita tudo contava como filtro | `FileFilter::takesAll` |
| Aplicativos encerrados junto com o shell | Todos no grupo do shell | Cada aplicativo tem um grupo próprio no systemd, e o portal o reconhece por ele |
| O teclado não voltava à janela ao trocar de conta | O ensaio da superfície terminava tarde | `stopRehearsal` na fila de eventos |
| O leitor de tela dizia "Menu de aplicativos" ao fechar o menu, e feriados como se fossem editáveis | Texto apagado com o menu ainda visível; itens sem a marca de só leitura | Correções no menu, no painel rápido e na agenda. O resultado da busca passou a ser falado |
| Mensagens do greetd escritas sobre a tela de entrada | A saída ia para o terminal | Vai para o registro do sistema |
| A tela de entrada esquecia tudo entre usos | A conta do greetd não tem pasta | Uma pasta própria, em `modelos/orla-login.conf` |
| A Galeria não era oferecida para WebP e TIFF | Faltavam na declaração | Oferecida. Não é a escolha padrão, porque o Qt só os abre com o pacote opcional `qt6-imageformats` |

## Limitações

- `Esc` na tela de bloqueio apaga o monitor. Quem faz isso é o próprio `kscreenlocker`, antes de o Orla receber a tecla. Qualquer tecla acende de novo.
- Três senhas erradas seguidas travam a conta por dez minutos. É a regra do sistema, igual no GDM.
- A placa acelerada do QEMU perde as imagens na suspensão, então a suspensão foi provada com desenho pelo processador. No computador do proprietário, com a placa NVIDIA, a volta da suspensão continua sem prova.
- Depois de uma suspensão, o QEMU não entrega mais o botão de energia. Antes dela, ele funciona.
- Bluetooth, bateria, Flatpak, compartilhamento de tela, NTFS e leitor de tela foram provados à mão, e não por testes repetíveis.
- Rádios de verdade, brilho, sensor da tampa e a placa NVIDIA não existem na máquina.
- O pacote foi montado para o processador deste computador, como `packages/README.md` explica.

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.
