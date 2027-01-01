# Skybox Cozy Sky Day

Cubemap di seis faces PNG, 1024×1024, na ordem OpenGL:

`px`, `nx`, `py`, `ny`, `pz`, `nz`.

Fonte: [Grab3D — Free Stylized Skyboxes](https://grab3d.com/skyboxes/).
Recurso utilizado: **Cozy Sky Day**, céu azul diurno com nuvens e horizonte.
Licença: **CC0 1.0**, permitindo redistribuição e modificação sem atribuição
obrigatória.

A implementação segue a técnica de cubemap apresentada nos exemplos do
[OpenGL 4 Shading Language Cookbook](https://github.com/PacktPublishing/OpenGL-4-Shading-Language-Cookbook-Third-Edition):
um cubo, `GL_TEXTURE_CUBE_MAP`, `samplerCube`, remoção da translação da matriz
View e profundidade `GL_LEQUAL` durante o desenho.
