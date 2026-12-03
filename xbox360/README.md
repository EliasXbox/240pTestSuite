# 240p Test Suite X360 Port

Primeira versão de referência do Wii2Xenon. O aplicativo reaproveita o módulo de controle, a composição em GX e os assets de interface e de padrões da versão Wii. A área lógica de 320×240 é apresentada em 4:3. O emulador usa o framebuffer de 1280×720.

## Build e execução

Clone o [Wii2Xenon no commit d1a2eb3](https://github.com/EliasXbox/Wii2Xenon/tree/d1a2eb322c4e5dea1e75f13f7b59872f96c98fb5/x360-runtime) ao lado deste repositório. No PowerShell, a partir da pasta xbox360, execute o comando abaixo. Use -RuntimeRoot para indicar um caminho diferente.

```powershell
./Build-Xex.ps1 -XdkRoot 'C:\caminho\para\XDK'
```

O build requer o compilador, o linker, o ImageXex, os headers e as bibliotecas do Xbox 360 XDK. Ele gera Test240p.xex, Wii2Xenon.lib e assets na pasta xbox360/build. Abra Test240p.xex no Xenia Canary com a pasta assets ao lado.

No título, use **cima/baixo** e **A**. Os atalhos aparecem na tabela.

| Tela | Atalho no título | Controles |
| --- | --- | --- |
| Convergence | A com o primeiro item selecionado | A, direita ou RB avança. Esquerda ou LB volta um padrão. B retorna ao título. |
| Gray Ramp | Y | B retorna ao título. |
| Solid Colors | Start | A ou RB avança. LB volta uma cor. B retorna ao título. |
| 3D + 2D | RB | A alterna a profundidade. X alterna entre o OBJ texturizado e o cubo. B retorna ao título. |
| Diagnostics | X | A restaura a cor da grade. B, X e Y mudam a cor. Start retorna ao título. |
| Stereo Audio | LB | Esquerda/direita seleciona o canal. A reproduz o tom. B retorna ao título. |

Para usar teclado no Xenia, acrescente `--hid=winkey --keyboard_mode=1 --keybind_a=J --keybind_b=K --keybind_x=L --keybind_y=P --keybind_start=X --keybind_left_shoulder=1 --keybind_right_shoulder=3`.

## Cobertura

A versão inclui os cinco padrões originais de convergência, a rampa de cinza e os cinco campos de cores sólidas. O diálogo estéreo gera um tom PCM de 600 Hz para o canal esquerdo, ambos os canais ou o direito. A medição de sincronismo audiovisual, os demais padrões e testes, a seleção de modos de vídeo e a saída física em 240p ainda estão pendentes.

Para testes automáticos no Xenia, compile com `-SmokeMixedScene -SmokeAudio` e indique um `-OutputDirectory` separado. O log registra a navegação do menu, a conclusão dos três buffers PCM, a projeção, a cena mista e os autotestes de controle, leitura e tempo. O teste PCM confirma a disposição das amostras por canal e a conclusão dos buffers. A escuta e a calibração da saída física são verificações separadas.

## Runtime e cliente

A biblioteca é compilada do diretório x360-runtime do Wii2Xenon, com implementação de GX via Direct3D 9, PAD via XInput, áudio PCM via XAudio2, leitura de arquivos, relógio e decodificação TPL RGBA8. O aplicativo é compilado e ligado separadamente. O ponto de entrada e os testes ficam em client, as rotinas adaptadas em suite e os arquivos de dados em assets.

As fontes locais de referência são Wii2Xenon no commit 216a6eb e 240p Test Suite no commit 3c16879. A licença do Test Suite está em [suite/LICENSE](suite/LICENSE).
