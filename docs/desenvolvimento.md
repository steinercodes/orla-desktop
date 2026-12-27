# Desenvolver o Orla

Para quem mexe no código. Para usar o Orla, comece pelo [README](../README.md).

O repositório público não tem o protótipo original (`design/*.html`, `*.css` e `*.js`) nem as 33 capturas de `referencias/`: não são necessários para montar o Orla, e uma parte não pode ser distribuída ([recursos e licenças](recursos-e-licencas.md)). Por isso, nele não passam as verificações que comparam com o protótipo: `tools/validate-package.py`, `theme`, `desktop`, `places`, `shell_frame_*` e algumas da tela de bloqueio.

## Comece aqui

1. Leia [CLAUDE.md](../CLAUDE.md) e [arquitetura](arquitetura.md).
2. Consulte [escopo de aplicativos](aplicativos.md), [roteiro](roteiro.md), [qualidade e segurança](qualidade-e-seguranca.md), [engenharia e testes](engenharia-e-testes.md) e [desenvolvimento aninhado](desenvolvimento-aninhado.md).
3. Abra o protótipo original (apenas demonstração, senha fictícia 1234):

   ```bash
   python3 -m http.server 4173 --bind 127.0.0.1 -d design
   ```

   Visite http://127.0.0.1:4173. Não utilize credenciais reais.
4. Consulte as capturas em `referencias/` e o mapa em [docs/mapa-do-design.md](mapa-do-design.md).
5. Entregue a pasta inteira ao Claude Code no CachyOS instalado na máquina de trabalho. O desenvolvimento diário ocorre em uma janela KWin aninhada, não em uma máquina virtual. A primeira mensagem está no fim de [docs/roteiro.md](roteiro.md).

## Construir e verificar

Precisa de Qt 6.11 ou mais novo, KDE Frameworks 6.33, KWin 6.8 com seus cabeçalhos, KDecoration3, os cabeçalhos do systemd, CMake, Ninja e das ferramentas do Clang. Tudo fica em `build/`; nada é instalado.

```bash
cmake --preset dev && cmake --build --preset dev   # construir
tools/check.sh --quick                             # verificar durante o trabalho
tools/check.sh                                     # verificar tudo, com sanitizers, antes de entregar
cmake --preset release && cmake --build --preset release && tools/run-orla.sh   # entrar no Orla numa janela, sem trocar a sessão atual
python3 tests/gallery/test_gallery.py --open       # abrir a galeria de controles numa janela
packages/build.sh                                  # montar o pacote, sem instalar
python3 tests/vm/test_vm.py                        # instalar, entrar, bloquear e desligar, numa máquina virtual
```

Depois de mudar um texto da interface, rode `tools/update_translations.py` e preencha a tradução em `resources/translations/`.

## O que está nesta versão

- Protótipo e as 33 capturas originais, intocados.
- Especificação nativa revisada: nove aplicativos próprios e dois slots de aplicativos externos.
- Módulo `Orla` com cores, fontes, ícones e controles comuns, preferências de aparência e uma galeria de desenvolvimento.
- Boas-vindas na primeira sessão da pessoa, com os primeiros passos (SPEC 0040).
- Primeira sessão: papel de parede, barra, doca, relógio, menu de aplicativos e os seis estilos, com aplicativos externos reais. Janelas com a moldura do Orla, encaixes, arranjos, alternador, atalhos e visão geral. Painel rápido com Wi-Fi, Bluetooth, som, brilho, luz noturna e mídia, ligado aos serviços do sistema. Avisos dos aplicativos, calendário com feriados e agenda com os eventos da pessoa. Bateria, modos de energia, desligar e reiniciar, e configuração dos monitores. Discos removíveis, pedidos de permissão administrativa e programas em segundo plano. Configurações, Arquivos, Avisos, Notas, Calculadora, Relógio, Calendário, Galeria e Mídia, os nove aplicativos próprios, e a área de trabalho com arquivos, lixeira e os widgets de relógio, agenda e mídia. Tela de bloqueio com os quatro relógios, avisos conforme a privacidade, música e energia. Portais para aplicativos isolados: captura e compartilhamento com consentimento, aparência, avisos, "abrir com", escolha de arquivos e as permissões guardadas. Contas do sistema e tela de entrada própria, opcional. Experimental: no computador, só em janela aninhada; a sessão completa foi provada numa máquina virtual, sem aparelhos físicos.
- Dados do protótipo preservados em `dados/`; `dados/native-profile.json` distingue o escopo, as exceções e os valores nativos específicos.
- Pacote `orla-desktop` para Arch Linux e CachyOS, em [packages](../packages/README.md): instalado, usado, atualizado e removido numa máquina virtual, nunca num computador físico. Com `--clean`, ele é montado para qualquer processador x86-64 e vai para um [repositório assinado](distribuicao.md).
- [Roteiro opcional](../modelos/LEIA.md) para usar a tela de entrada do Orla com o greetd, provado na máquina virtual, com a volta.
- [Testes em máquina virtual](../tests/vm/README.md) para o que não deve ser tentado no computador de quem desenvolve.
- Inicializador `tools/run-nested.sh` para uma janela básica KWin, sem mudar a sessão atual. Consultar [desenvolvimento aninhado](desenvolvimento-aninhado.md) antes de executar.

**Não é um instalador.** Não execute modelos de sessão, alteração de login ou configuração de serviços na máquina de trabalho. A etapa inicial é a prova de viabilidade em KWin aninhado, com configurações e barramento de sessão separados. Isso não equivale a uma sandbox de segurança. Login, bloqueio real e mudanças globais só foram feitos na máquina virtual. No computador, dependem de aprovação.

Consulte a [matriz de compatibilidade](compatibilidade.md), a [revisão v4](revisao-v4.md), o [histórico v3](revisao-v3.md) e a [procedência dos recursos](recursos-e-licencas.md).
