/**
 * @file read_prompt.cpp
 * @brief Lee y muestra el contenido de prompt.md.
 *
 * @details Programa simple que abre el archivo prompt.md ubicado en el directorio
 * actual y muestra su contenido por la consola. Sirve como ejemplo de lectura de
 * archivos en C++ para Raspberry Pi.
 *
 * @author Proyecto BASIC
 * @version 1.0.0
 */

#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>

int main() {
    namespace fs = std::filesystem;

    // Ruta del archivo prompt.md (en el directorio actual o relativo)
    fs::path promptPath = fs::current_path() / "prompt.md";

    // Verificar que el archivo existe
    if (!fs::exists(promptPath)) {
        std::cerr << "Error: No se pudo encontrar el archivo " << promptPath << std::endl;
        return 1;
    }

    // Abrir y leer el archivo
    std::ifstream promptFile(promptPath);
    if (!promptFile.is_open()) {
        std::cerr << "Error: No se pudo abrir el archivo " << promptPath << std::endl;
        return 1;
    }

    std::cout << "Contenido de " << promptPath << ":\n";
    std::cout << std::string(60, '=') << std::endl;

    std::string line;
    while (std::getline(promptFile, line)) {
        std::cout << line << std::endl;
    }

    std::cout << std::string(60, '=') << std::endl;
    std::cout << "Fin del archivo prompt.md" << std::endl;

    promptFile.close();
    return 0;
}