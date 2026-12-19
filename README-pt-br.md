# dgc - Gerador de Projetos em C23

[English](README.md) | **Português (PT-BR)**

O `dgc` é uma ferramenta de linha de comando (CLI) moderna e leve escrita em **C (C23)**, projetada para criar (*scaffold*) rapidamente novos projetos em C configurados com **CMake**, **Ninja** e **vcpkg**.

## Funcionalidades

- **Padrão C23 Moderno**: Desenvolvido utilizando recursos contemporâneos da linguagem, incluindo a diretiva `#embed` para embutir templates de texto diretamente no binário em tempo de compilação (sem dependências de arquivos externos em tempo de execução).
- **Arquitetura Modular de Comandos**: Registro centralizado de comandos e parsing dedicado de opções, facilitando a adição de novos comandos e flags.
- **Pronto para Uso**: Gera uma estrutura completa de projeto contendo códigos-fonte, cabeçalhos, presets de build e regras de ignore.
- **CMake Presets**: Configurações de compilação padronizadas e prontas para uso.
- **Integração com vcpkg**: Preparado para gerenciamento de dependências usando o modo manifesto (`vcpkg.json`).
- **Interface Visual Limpa**: Saídas no terminal estilizadas com cores ANSI e uma visualização em árvore da estrutura criada.

## Funcionalidades Futuras

- [X] Opção para gerar um projeto sem a API de strings `string_t`.
- [ ] Opção para gerar um projeto com uma API de servidor HTTP.
- [X] Compilar projetos usando o `dgc`.
- [X] Adicionar dependências do vcpkg usando o `dgc`.

## Pré-requisitos

Certifique-se de ter as seguintes ferramentas instaladas no seu sistema:
- **CMake** (versão 3.21 ou superior)
- **Ninja** (sistema de build)
- **vcpkg** (com a variável de ambiente `VCPKG_ROOT` configurada)
- Um compilador compatível com C23 (como **GCC 14+** ou **Clang 18+**)

## Compilação e Instalação

### 1. Clonar e Configurar
```bash
git clone https://github.com/matheusgondra/dgc.git
cd dgc
cmake --preset gcc
```

### 2. Compilar o Binário
```bash
cmake --build --preset gcc
```

### Presets CMake Disponíveis

O projeto fornece presets Debug e Release para GCC e Clang. O preset `base` é oculto e compartilha as configurações comuns; use um dos seguintes presets:

| Preset | Compilador | Comando de configuração | Comando de compilação |
| --- | --- | --- | --- |
| `gcc` | GCC | `cmake --preset gcc` | `cmake --build --preset gcc` |
| `gcc-release` | GCC | `cmake --preset gcc-release` | `cmake --build --preset gcc-release` |
| `clang` | Clang | `cmake --preset clang` | `cmake --build --preset clang` |
| `clang-release` | Clang | `cmake --preset clang-release` | `cmake --build --preset clang-release` |

### 3. Instalar Globalmente (Opcional)
Para disponibilizar o `dgc` globalmente no `PATH` do seu sistema:
```bash
sudo cmake --install build
```

## Como Usar

Gere um novo projeto C23 usando o comando `new`:
```bash
dgc new [opções] <nome_do_projeto>
```

Exemplo:
```bash
dgc new meu_projeto_c23
```

Adicione dependências com o comando `add`, como o [cURL](https://curl.se/), a partir da pasta raiz do projeto gerado:
```bash
cd meu_projeto_c23
dgc add curl
```

Compile o projeto a partir da pasta raiz. O preset padrão é `gcc`; use `--preset clang` para selecionar o Clang:
```bash
dgc build
dgc build --preset clang
dgc run
dgc run -- argumento1 argumento2
```

### Comandos
- `new [opções] <nome_do_projeto>`: Cria um novo projeto em C23.
- `add <dependencia>`: Adiciona a dependência via vcpkg no projeto e configura o CMakeList.txt
- `build [--preset gcc|clang]`: Configura e compila o projeto usando o CMake.
- `run [-- argumentos...]`: Executa o binário compilado do projeto, repassando os argumentos informados. Use `--` antes dos argumentos que começam com `-`.

## Licença
Este projeto é de código aberto e está disponível sob a Licença MIT.