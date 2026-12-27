# Usar a tela de entrada do Orla

O Orla funciona com o gerenciador de login que o computador já tem, como o GDM: basta escolher "Orla" na lista de sessões. **Este guia é opcional.** Ele troca o GDM pela tela de entrada do próprio Orla, aberta pelo greetd (SPEC 0024, ADR 0017).

O pacote não faz essa troca sozinho e não ativa nenhum serviço. Os dois modelos desta pasta são instalados só como documentação, em `/usr/share/doc/orla-desktop`:

| Arquivo | Destino | Para que serve |
|---|---|---|
| `greetd.toml` | `/etc/greetd/config.toml` | Diz ao greetd para abrir a tela de entrada do Orla |
| `orla-login.conf` | `/etc/tmpfiles.d/orla-login.conf` | Cria `/var/lib/orla-login`, onde a tela guarda quem entrou por último e a sessão escolhida. Nenhuma senha |

A ida e a volta foram feitas numa máquina virtual com GDM (SPEC 0037). Nunca foram feitas num computador de trabalho.

## Antes

1. Entre pelo menos uma vez no Orla pelo gerenciador atual. Se ele não abrir por lá, também não vai abrir por aqui.
2. Tenha à mão um jeito de entrar sem tela gráfica. `Ctrl+Alt+F3` abre um terminal de texto: entre com a sua conta e confira que `sudo` funciona.
3. Faça um instantâneo do sistema, se o seu disco permitir.

## Ida

Os comandos mudam o computador e pedem senha.

```bash
sudo pacman -S --needed greetd
sudo cp /etc/greetd/config.toml /etc/greetd/config.toml.antes
sudo cp /usr/share/doc/orla-desktop/greetd.toml /etc/greetd/config.toml
sudo cp /usr/share/doc/orla-desktop/orla-login.conf /etc/tmpfiles.d/
sudo systemd-tmpfiles --create orla-login.conf
sudo systemctl disable gdm      # ou o gerenciador em uso: sddm, plasmalogin, lightdm
sudo systemctl enable greetd
```

Salve o que estiver aberto e reinicie. A troca só acontece ao reiniciar: a sessão em uso não é encerrada por esses comandos.

## Volta

De um terminal, inclusive o de texto (`Ctrl+Alt+F3`):

```bash
sudo systemctl disable greetd
sudo systemctl enable gdm
sudo cp /etc/greetd/config.toml.antes /etc/greetd/config.toml
sudo rm -r /etc/tmpfiles.d/orla-login.conf /var/lib/orla-login
```

Reinicie. Os dois últimos comandos só arrumam a casa: o GDM volta sem eles.

**Faça a volta antes de remover o pacote.** Sem o Orla, o greetd não teria o que abrir, e o computador ficaria só com o terminal de texto.

## Se a tela de entrada não aparecer

- `Ctrl+Alt+F3` abre o terminal de texto. Faça a volta acima.
- `journalctl -b -u greetd` mostra o motivo.
- Três senhas erradas seguidas travam a conta por dez minutos. É a regra do sistema (`pam_faillock`), igual no GDM. `sudo faillock --user CONTA --reset` destrava.

## O que não existe mais aqui

Os modelos da sessão, do shell e dos portais deram lugar aos arquivos do produto: `resources/login`, `resources/programs` e `resources/portal`. O pacote está em `packages/`.
