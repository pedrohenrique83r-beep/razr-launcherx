# RAZR Launcher — PS4 Homebrew Project

## Build Targets

### `build_host` (Linux — testes)
- Script: `scripts/build_host.sh`
- Output: `build_host/bin/razr_launcher`
- Usa CMake + GCC/Clang nativo do Linux.
- **Não** é executável no PS4.

### `build_ps4` (PS4 Homebrew — OpenOrbis Toolchain)
- Script: `scripts/build_ps4.sh`
- Requer: `OO_PS4_TOOLCHAIN` definido, `clang`, `lld`, `create-fself`, `PkgTool` (LibOrbisPkg).
- Output ELF: `ps4_project/build/razr_launcher.elf`
- Output EBOOT: `ps4_project/eboot/eboot.bin`
- Output GP4: `ps4_project/build/razr_launcher.gp4`
- Output PKG: `ps4_project/output/razr_launcher.pkg` (gerado com `PkgTool pkg_build`)

## Estrutura PS4

```
ps4_project/
├── boot/boot.bin           # Entry point PS4
├── eboot/eboot.bin         # Main executable (SELF/ELF)
├── sce_sys/
│   ├── param.sfo           # Metadata da aplicação
│   └── eboot.xml           # Informações do eboot
└── build/
    ├── razr_launcher.elf   # ELF Orbis
    └── razr_launcher.gp4   # Projeto LibOrbisPkg
```

## Como gerar o PKG (ambiente x86_64 Linux com OpenOrbis)

```bash
export OO_PS4_TOOLCHAIN=/caminho/para/OpenOrbis-PS4-Toolchain
./scripts/build_ps4.sh
PkgTool pkg_build ps4_project/build/razr_launcher.gp4 ps4_project/output/razr_launcher.pkg
```

## Limitações do ambiente atual (Alpine Linux aarch64 no proot)

- **Não é possível gerar ELF/eboot/PKG reais neste ambiente.**
- A toolchain OpenOrbis PS4 é distribuída para hosts x86_64 Linux, não aarch64.
- Não há como baixar ou compilar a toolchain OpenOrbis neste sandbox.
- Os scripts e estrutura estão prontos para rodar quando um ambiente x86_64 Linux com OpenOrbis estiver disponível.

## Compatibilidade de firmware

- O código detecta firmware via `src/compatibility/firmware.c`.
- Testado em build host com firmware 9.00 (PS4 Pro).
- Não testado em console real — necessário hardware PS4 para validação.
- Compatível com PS4 Fat, Slim e Pro no nível de código (mesma arquitetura x86_64).