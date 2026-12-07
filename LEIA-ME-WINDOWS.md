# Compilação Windows portátil

**Estado: preparação incompleta, não validada no Windows.** O ZIP do GitHub contém fontes e scripts, não contém o SDK.

Extraia o ZIP em uma pasta gravável, em uma máquina onde você tenha autorização para executar programas portáteis. Prepare a pasta `sdk` na raiz:

- `sdk/mingw64/bin`: GCC/G++ x64 compatível com o Qt.
- `sdk/qt`: Qt 6.4 ou superior para MinGW x64, incluindo OpenGLWidgets, plugins e windeployqt.
- `sdk/assimp`: Assimp compilado com o mesmo toolchain, com DLLs e configuração CMake.
- `sdk/glm`: GLM com configuração CMake.
- `sdk/cmake/bin`: CMake 3.21 ou superior.
- `sdk/ninja`: ninja.exe.
- `sdk/python`: Python portátil, se necessário para os testes.

Execute `COMPILAR-WINDOWS.bat`. O script tenta compilar, executar CTest, instalar e empacotar o DSP. Envie `resultado-compilacao.txt`, inclusive se ocorrer erro. O ZIP de saída esperado é `DSP-Windows-x64.zip`.

Não altere políticas de segurança da máquina. Se a execução for bloqueada, registre o erro e solicite autorização ao responsável.

O benchmark automatizado e o SDK completo ainda não estão incluídos. Não há garantia de compilação até validar o conjunto de ferramentas compatíveis.
