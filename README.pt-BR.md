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

Requisitos: Windows 10/11 x64, Visual Studio 2022+ com carga de trabalho C++, CMake 3.20+, git, [Inno Setup 6](https://jrsoftware.org/isinfo.php) e OBS Studio 33+ instalado (o build lê as bibliotecas dele).

### Build rápido

Abra o Prompt de Comando ou PowerShell na pasta do repositório e execute:

```cmd
.\scripts\build.bat
```

Isso executa a cadeia completa de build:
1. Verifica/instala dependências (headers libobs, headers FFmpeg, bibliotecas de importação)
2. Executa CMake para configurar o build
3. Compila a DLL do plugin (`easy-srt-input.dll`)
4. Compila o instalador Windows (`out\easy-srt-input-setup.exe`)

### Build manual (passo a passo)

Se preferir executar os passos individualmente ou fazer troubleshooting:

**Passo 1: Preparar dependências** (necessário uma vez por ambiente)
```cmd
.\scripts\setup-deps.bat
```

Isso baixa:
- Headers libobs do repositório [OBS Studio](https://github.com/obsproject/obs-studio) (tag 33.0.3)
- Headers FFmpeg do repositório [FFmpeg](https://github.com/FFmpeg/FFmpeg) (tag n8.1)
- Gera bibliotecas de importação a partir das DLLs do seu OBS Studio instalado

Passe um caminho customizado do OBS se necessário:
```cmd
.\scripts\setup-deps.bat -ObsDir "C:\Caminho\Para\OBS"
```

**Passo 2: Compilar o plugin**
```cmd
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
```

**Passo 3: Compilar o instalador**
```cmd
"C:\Program Files\Inno Setup 6\ISCC.exe" installer\easy-srt-input.iss
```

O instalador é criado em `out\easy-srt-input-setup.exe`.

### Revisando os scripts de build

Os scripts de build (`scripts\build.bat` e `scripts\setup-deps.bat`) são **arquivos batch simples** — fáceis de ler e revisar. Usam ferramentas padrão do Windows e chamadas transparentes para `git`, `cmake`, `dumpbin` e `lib.exe`. Todas as operações são exibidas no console.

Um workflow do GitHub Actions (`.github/workflows/build.yml`) executa os mesmos passos em CI e anexa o instalador às releases com tag `v*`.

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
