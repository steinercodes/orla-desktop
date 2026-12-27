# Instalar o Orla

O Orla entra como mais uma opção na tela de entrada. O ambiente que você já usa continua lá, e nada das suas preferências ou dos seus arquivos muda.

## Serve para o meu computador?

- Arch Linux, CachyOS ou outra derivada que acompanhe os repositórios do Arch sem atraso, em processador x86-64.
- KWin 6.8 e Qt 6.11, ou mais novos. O `pacman` traz o que faltar.
- Distribuições que seguram atualizações, como o Manjaro, podem ficar com um KWin diferente do que o Orla espera. Debian, Ubuntu e Fedora não têm pacote.

**É uma versão alfa.** Leia o que já foi provado em [compatibilidade.md](compatibilidade.md) e tenha outro ambiente instalado para onde voltar.

## Instalar

1. Baixe a chave de quem publica e veja a impressão digital dela:

   ```bash
   curl -fLO https://github.com/steinercodes/orla-desktop/releases/download/x86_64/orla.asc
   gpg --show-keys --fingerprint orla.asc
   ```

   Ela tem de ser igual a `7800 1016 5C45 0E8D E385  98FF 408E F83D 8D79 A748`. Se não for, pare aqui.

2. Aceite a chave neste computador:

   ```bash
   sudo pacman-key --add orla.asc
   sudo pacman-key --lsign-key 780010165C450E8DE38598FF408EF83D8D79A748
   ```

3. Acrescente o repositório ao fim de `/etc/pacman.conf`:

   ```ini
   [orla]
   SigLevel = Required
   Server = https://github.com/steinercodes/orla-desktop/releases/download/$arch
   ```

4. Atualize o sistema e instale:

   ```bash
   sudo pacman -Syu orla-desktop
   ```

5. Saia da sessão, clique na engrenagem da tela de entrada e escolha **Orla**. Se ele não aparecer na lista, reinicie o computador.

Na primeira vez, uma apresentação mostra o caminho.

## Atualizar

O Orla se atualiza com o sistema, por `sudo pacman -Syu`. A versão nova vale por inteiro depois de sair da sessão e entrar de novo. O que mudou está nas [novidades](novidades.md).

Se um KWin novo chegar antes do Orla correspondente, o `pacman` avisa. A sessão continua abrindo, com a moldura comum das janelas e sem a visão geral, até o Orla novo chegar.

## Voltar à versão anterior

As versões antigas continuam no repositório:

```bash
sudo pacman -U https://github.com/steinercodes/orla-desktop/releases/download/x86_64/orla-desktop-VERSAO-x86_64.pkg.tar.zst
```

## Remover

```bash
sudo pacman -R orla-desktop
```

Depois, apague de `/etc/pacman.conf` as três linhas do repositório. Suas notas, imagens e preferências ficam onde estão.
