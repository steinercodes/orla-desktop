# Pacote do Orla

Um pacote só, `orla-desktop`, para Arch Linux e CachyOS. Ele acrescenta a sessão "Orla" à lista da tela de entrada. Não remove nem altera GNOME, KDE, o gerenciador de login ou qualquer preferência, e não liga nenhum serviço.

**Ainda não foi instalado num computador físico.** Foi instalado, usado, atualizado e removido numa máquina virtual com GNOME (SPEC 0037). A volta à versão anterior foi provada numa cópia descartável do sistema (SPEC 0035).

## Montar

```bash
packages/build.sh
```

Usa os arquivos do repositório como estão agora e deixa o pacote em `build/package`. Não instala nada, nem dependências: se faltar alguma, o `makepkg` diz qual e para. São necessários os mesmos programas de `README.md`, sem os de teste.

O pacote segue as opções de `/etc/makepkg.conf`. No CachyOS elas incluem `-march=native`: o resultado serve para o processador deste computador, e pode não abrir em outro mais antigo. Ele também guarda o nome da pasta em que foi montado. Por isso, serve só para uso próprio.

Para outras pessoas:

```bash
packages/build.sh --clean
```

Este monta o pacote num Arch Linux à parte, em `build/clean`, com os repositórios oficiais e para qualquer processador x86-64. Não usa o administrador nem muda nada fora dessa pasta. Na primeira vez baixa cerca de 1 GB. Precisa de `arch-install-scripts`. Como publicar o resultado está em [distribuicao.md](../docs/distribuicao.md).

## Testar sem instalar

```bash
python3 tests/package/test_package.py build/package/orla-desktop-*.pkg.tar.zst
```

Os programas do teste veem o `/usr` real, só para leitura, e uma cópia da lista de pacotes. O que escrevem vai para uma pasta temporária, apagada no fim. Para ensaiar uma atualização do sistema antes de fazê-la, baixe os pacotes novos numa pasta e rode o mesmo comando com `ORLA_UPDATES=PASTA`.

## Instalar, atualizar, voltar e remover

Estes comandos mudam o computador e pedem senha. São para quem decidir usar o Orla de verdade.

```bash
sudo pacman -U build/package/orla-desktop-VERSAO-x86_64.pkg.tar.zst   # instalar, atualizar ou voltar a uma versão guardada
sudo pacman -R orla-desktop                                            # remover
```

Depois de instalar, encerre a sessão e escolha "Orla" na engrenagem da tela de entrada. Se a engrenagem ainda não mostrar o Orla, reinicie o computador: o GDM só lê a lista de sessões quando começa. As outras sessões continuam lá.

Quem quiser também a tela de entrada do Orla encontra o roteiro em `/usr/share/doc/orla-desktop/LEIA.md`.

Remover o pacote não apaga nada da pessoa. Ficam, para uma nova instalação, `~/.config/orlarc`, `~/.config/orla`, `~/.config/orla-mimeapps.list`, `~/.local/share/orla` (agenda, favoritos e papéis de parede próprios) e `~/.local/state/orla`. Notas, imagens e músicas são arquivos comuns nas pastas da pessoa.

## Quando o sistema se atualiza

O pacote não fixa a versão do KWin nem a de nenhuma biblioteca, porque isso travaria a atualização do sistema inteiro. Em troca, o Orla precisa ser montado de novo em alguns casos. O gancho `orla-fit` do `pacman` avisa na hora, e nunca impede a atualização.

| O que mudou | O que acontece até montar de novo |
|---|---|
| KWin com outro número | O KWin recusa os cantos, a visão geral e a moldura do Orla. A sessão abre com a moldura comum, e um aviso explica |
| KWin recompilado com o mesmo número | Continua funcionando: o KWin só compara o número. O gancho não avisa. Se os efeitos forem recusados mesmo assim, a sessão mostra o aviso |
| Biblioteca com outro número, como ICU ou libical | O Orla não abre. Uma janela diz o que falta, com botões para o terminal, tentar de novo e sair. As outras sessões não são afetadas |

## Provar a montagem do GitHub

```bash
python3 tests/package/test_workflow.py [PACOTE-LIMPO]
```

Roda os passos de `.github/workflows/package.yml` em sistemas Arch descartáveis, dentro de `build/clean`, com uma chave de teste e uma pasta no lugar do GitHub. Com um pacote pronto, só o `makepkg` é de mentira. Sem um pacote, monta um, o que leva alguns minutos a mais. Precisa de rede e fica fora de `tools/check.sh`.
