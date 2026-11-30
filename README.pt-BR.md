# Easy SRT Input

[English](README.md) | **Português (Brasil)**

**Easy SRT Input** é um plugin **open source** para o **OBS Studio** que adiciona uma fonte de entrada SRT. Ele recebe streams [SRT](https://github.com/Haivision/srt) ao vivo nos modos **Caller**, **Listener** ou **Rendezvous**, com parâmetros configuráveis.

O plugin não traz bibliotecas próprias de SRT ou codecs: usa o FFmpeg (compilado com libSRT) que já vem junto com o OBS Studio.

## Compatibilidade

| Item | Suportado |
|---|---|
| Sistema | Windows 10/11, 64 bits |
| OBS Studio | **33.0 ou mais novo** (precisa do FFmpeg 8 / `avformat-62` incluso) |
| OBS antigo (≤ 32) | Não suportado |
| Linux / macOS | Não suportado (instalador e scripts são só para Windows) |
| Transporte | SRT com MPEG-TS (saída comum de ffmpeg, vMix, OBS, encoders etc.) |

## Instalação

1. Baixe `easy-srt-input-setup.exe` na página de [Releases](../../releases) (ou compile, veja abaixo).
2. Feche o OBS Studio.
3. Execute o instalador como administrador. Ele localiza o OBS Studio sozinho (não pede pasta) e copia:
   - `<OBS>\obs-plugins\64bit\easy-srt-input.dll`
   - `<OBS>\data\obs-plugins\easy-srt-input\locale\*.ini`
4. Abra o OBS, clique em **+** em *Fontes* e escolha **Easy SRT Input**.

Se o OBS perguntar sobre o Modo de Segurança após um fechamento incorreto, escolha o **modo normal**; o Modo de Segurança desativa plugins de terceiros.

Para desinstalar, use *Configurações do Windows > Aplicativos*.

## Como usar

A janela de propriedades é dinâmica: os campos mudam conforme o **SRT Type**.

| Campo | Caller | Listener | Rendezvous |
|---|:-:|:-:|:-:|
| Host Name | sim | – | sim |
| IPv6 (checkbox) | – | sim | – |
| Latency (ms) | sim | sim | sim |
| Port | sim | sim | sim |
| Decoder Delay (ms) | sim | sim | sim |
| Stream ID | sim | sim | sim |
| Passphrase | sim | sim | sim |
| Key Length (32 / 24 / 16) | sim | sim | sim |
| Audio Track (All, Track 1–8) | sim | sim | sim |

- **Caller**: o OBS conecta a um listener SRT remoto (Host Name + Port).
- **Listener**: o OBS espera um transmissor na Port informada (todas as interfaces; marque **IPv6** para aceitar também IPv6). Libere a porta no firewall/roteador.
- **Rendezvous**: os dois lados conectam um ao outro usando a mesma Port.
- **Latency**: latência de recepção SRT (padrão 120 ms).
- **Decoder Delay**: atraso extra antes da decodificação (útil para sincronizar com outras fontes).
- **Passphrase**: de 10 a 64 caracteres. Quando preenchida, a **Key Length** é aplicada (16, 24 ou 32 bytes). Vazia = sem criptografia.
- **Audio Track**: *All* mistura todos os áudios do MPEG-TS recebido; *Track N* escolhe o N-ésimo áudio.
- A fonte reconecta automaticamente se a conexão cair.

### Teste rápido com ffmpeg

OBS como **Listener** na porta 9000:

```
ffmpeg -re -f lavfi -i testsrc2=size=1280x720:rate=30 -f lavfi -i sine=frequency=440:sample_rate=48000 ^
  -c:v libx264 -preset ultrafast -tune zerolatency -c:a aac -f mpegts "srt://127.0.0.1:9000?mode=caller"
```

## Compilar a partir do código-fonte

Requisitos: Windows x64, Visual Studio com carga de trabalho C++, CMake 3.20+, git, [Inno Setup 6](https://jrsoftware.org/isinfo.php) e OBS Studio 33+ instalado (o build lê as bibliotecas dele).

```powershell
.\scripts\build.ps1
```

O script executa `scripts\setup-deps.ps1` (baixa os headers do libobs e do FFmpeg e gera as bibliotecas de importação a partir do OBS instalado), compila `easy-srt-input.dll` com CMake e gera `out\easy-srt-input-setup.exe`. Um workflow do GitHub Actions (`.github/workflows/build.yml`) faz o mesmo e anexa o instalador às releases com tag `v*`.

## Estrutura do projeto

```
src/         código-fonte do plugin (C++17)
data/locale/ textos da interface (en-US, pt-BR)
resources/   recurso de versão do Windows
installer/   script do instalador (Inno Setup)
scripts/     preparo de dependências e build
.github/     workflow de CI
```

## Contribuindo

Issues e pull requests são bem-vindos. Traduções: adicione `data/locale/<idioma>.ini` com as chaves de `en-US.ini`.

## Licença

Software livre e de código aberto sob a **GNU GPL v2 ou posterior** (veja [LICENSE](LICENSE)). Você pode usar, estudar, modificar e redistribuir sob esses termos. O plugin se liga em tempo de execução ao OBS Studio (GPL-2.0-or-later) e ao FFmpeg.
