# Adicionar personagens externos ao DSP

O DSP carrega definições de personagens na inicialização. Para adicionar um personagem novo, não é necessário recompilar o programa: basta colocar a definição JSON e os recursos referenciados nos diretórios da instalação e reiniciar o DSP.

## Onde colocar os arquivos

Na pasta da build portátil, mantenha esta estrutura:

```text
DSP/
├── DSP
├── catalog/
│   ├── demons.json
│   └── characters/
│       ├── Thor.json
│       └── MeuPersonagem.json
├── animations/
├── models/
└── ...
```

No Windows, o executável será `DSP.exe`. No Linux, use o nome do executável fornecido pela build.

**Atenção:** o JSON do personagem deve ficar diretamente em `catalog/characters/`. Não coloque o modelo de exemplo ou arquivos auxiliares nessa pasta, pois todo JSON ali é tratado como uma definição de personagem.

## Criar a definição

1. Copie um JSON de personagem que já funcione, por exemplo `catalog/characters/Thor.json`.
2. Renomeie a cópia para `MeuPersonagem.json`.
3. Dentro do JSON, altere o campo `id` para `MeuPersonagem`. O nome do arquivo, sem `.json`, precisa ser exatamente igual ao `id`.
4. Edite nome, descrição, raça, atributos, afinidades, habilidades e demais propriedades necessárias.
5. Atualize os caminhos de modelo, retrato e animações para os arquivos do novo personagem.

É mais seguro começar copiando uma definição funcional compatível com o tipo de recurso que será usado (modelo 3D ou personagem 2D) e modificar os campos necessários, em vez de criar um JSON do zero.

## Caminhos dos recursos

Os caminhos informados em `model`, `portrait` e `clipPath` são relativos à pasta raiz de recursos, isto é, à pasta que contém `catalog/`, `models/` e `animations/`.

Exemplo: se o JSON contém:

```json
{
  "model": "models/MeuPersonagem/model.DAE",
  "clipPath": "animations/meu-personagem.json"
}
```

os arquivos devem existir em:

```text
DSP/models/MeuPersonagem/model.DAE
DSP/animations/meu-personagem.json
```

Não basta adicionar o JSON: o modelo, as texturas, o retrato e os arquivos de animação referenciados também precisam estar presentes e ser compatíveis com o formato esperado.

## Validar e iniciar

- Confira se o nome do arquivo corresponde ao campo `id`.
- Confira se o JSON é válido e contém `"version": 1`.
- Confira se existe uma animação `idle` na definição.
- Confira se todos os caminhos de recursos apontam para arquivos existentes.
- Feche completamente o DSP e abra-o novamente. O catálogo é carregado na inicialização; não há recarga automática durante a execução.

Se o DSP não iniciar após a inclusão do arquivo, verifique o log de inicialização. Uma definição JSON inválida pode impedir o carregamento do catálogo inteiro.

## Não é necessário

- Alterar `catalog/demons.json`.
- Adicionar o personagem ao código C++.
- Recompilar o DSP.
- Criar uma pasta separada para personagens personalizados.

O arquivo JSON e seus recursos ficam externos ao executável. Assim, você pode distribuir ou adicionar personagens copiando arquivos para a pasta da build.
