/**
 * @file main.cpp
 * @brief Главный исполняемый файл LBM решателя
 * 
 * Использование:
 *   lbm                    - интерактивное меню
 *   lbm --config file.yaml - запуск из конкретного файла
 *   lbm -c file.yaml       - то же самое
 * 
 * Также поддерживается файл task.name с названием задачи
 */

#include "core/config_reader.hpp"
#include "core/case_builder.hpp"
#include <boost/program_options.hpp>
#include <boost/filesystem.hpp>
#include <iostream>
#include <fstream>
#include <exception>
#include <vector>
#include <algorithm>

namespace po = boost::program_options;
namespace fs = boost::filesystem;

// Структура для хранения информации о задаче
struct CaseInfo {
    std::string name;
    std::string path;
    std::string description;
};

// Поиск доступных задач в директории cases/
std::vector<CaseInfo> findAvailableCases(const std::string& cases_dir) {
    std::vector<CaseInfo> cases;
    
    if (!fs::exists(cases_dir) || !fs::is_directory(cases_dir)) {
        return cases;
    }
    
    for (fs::directory_iterator it(cases_dir); it != fs::directory_iterator(); ++it) {
        if (fs::is_directory(it->status())) {
            std::string case_name = it->path().filename().string();
            std::string yaml_file = it->path().string() + "/" + case_name + ".yaml";
            
            if (fs::exists(yaml_file)) {
                CaseInfo info;
                info.name = case_name;
                info.path = yaml_file;
                info.description = ""; // Можно добавить чтение описания из YAML
                cases.push_back(info);
            }
        }
    }
    
    // Сортируем по имени
    std::sort(cases.begin(), cases.end(), 
              [](const CaseInfo& a, const CaseInfo& b) { return a.name < b.name; });
    
    return cases;
}

// Чтение имени задачи из task.name
std::string readTaskName() {
    std::ifstream file("task.name");
    if (file.is_open()) {
        std::string task_name;
        std::getline(file, task_name);
        file.close();
        
        // Убираем пробелы
        task_name.erase(0, task_name.find_first_not_of(" \t\n\r"));
        task_name.erase(task_name.find_last_not_of(" \t\n\r") + 1);
        
        return task_name;
    }
    return "";
}

// Запись имени задачи в task.name
void writeTaskName(const std::string& task_name) {
    std::ofstream file("task.name");
    if (file.is_open()) {
        file << task_name << std::endl;
        file.close();
    }
}

// Интерактивное меню выбора задачи
std::string interactiveMenu(const std::vector<CaseInfo>& cases) {
    std::cout << "\n╔════════════════════════════════════════╗" << std::endl;
    std::cout << "║   LBM Solver - Interactive Mode       ║" << std::endl;
    std::cout << "╚════════════════════════════════════════╝\n" << std::endl;
    
    if (cases.empty()) {
        std::cout << "❌ No cases found in 'cases/' directory" << std::endl;
        return "";
    }
    
    std::cout << "Available cases:\n" << std::endl;
    for (size_t i = 0; i < cases.size(); ++i) {
        std::cout << "  " << (i + 1) << ") " << cases[i].name << std::endl;
    }
    
    std::cout << "\n  0) Exit" << std::endl;
    
    std::cout << "\nSelect case number: ";
    
    int choice;
    std::cin >> choice;
    
    if (choice == 0) {
        std::cout << "Bye! 👋" << std::endl;
        return "";
    }
    
    if (choice < 1 || choice > static_cast<int>(cases.size())) {
        std::cout << "❌ Invalid choice" << std::endl;
        return "";
    }
    
    return cases[choice - 1].path;
}

int main(int argc, char** argv) {
    try {
        // Парсинг аргументов командной строки
        po::options_description desc("LBM Solver - Lattice Boltzmann Method Solver");
        desc.add_options()
            ("help,h", "Show help message")
            ("config,c", po::value<std::string>(), "Path to configuration file (YAML)")
            ("version,v", "Show version information")
            ("list,l", "List available cases")
        ;
        
        po::variables_map vm;
        po::store(po::parse_command_line(argc, argv, desc), vm);
        po::notify(vm);
        
        // Обработка опций
        if (vm.count("help")) {
            std::cout << desc << std::endl;
            std::cout << "\nUsage modes:" << std::endl;
            std::cout << "  lbm                          - Interactive menu" << std::endl;
            std::cout << "  lbm --config task.yaml       - Run specific config" << std::endl;
            std::cout << "  lbm --list                   - Show available cases" << std::endl;
            std::cout << "\nTask file:" << std::endl;
            std::cout << "  Create 'task.name' with case name (e.g., 'cylinder_flow')" << std::endl;
            std::cout << "  Solver will automatically use cases/<name>/<name>.yaml" << std::endl;
            return 0;
        }
        
        if (vm.count("version")) {
            std::cout << "LBM Solver v1.0.0" << std::endl;
            std::cout << "3D Lattice Boltzmann Method Solver" << std::endl;
            return 0;
        }
        
        // Поиск доступных задач
        std::string cases_dir = "../cases";
        if (!fs::exists(cases_dir)) {
            cases_dir = "cases"; // Если запуск из корня проекта
        }
        
        std::vector<CaseInfo> available_cases = findAvailableCases(cases_dir);
        
        if (vm.count("list")) {
            std::cout << "\nAvailable cases:" << std::endl;
            for (const auto& c : available_cases) {
                std::cout << "  - " << c.name << std::endl;
            }
            return 0;
        }
        
        std::string config_file;
        
        // Режим 1: Явно указан --config
        if (vm.count("config")) {
            config_file = vm["config"].as<std::string>();
        }
        // Режим 2: Проверяем task.name
        else {
            std::string task_name = readTaskName();
            
            if (!task_name.empty()) {
                // Ищем задачу с таким именем
                auto it = std::find_if(available_cases.begin(), available_cases.end(),
                                      [&task_name](const CaseInfo& c) { return c.name == task_name; });
                
                if (it != available_cases.end()) {
                    config_file = it->path;
                    std::cout << "📋 Using task from task.name: " << task_name << std::endl;
                } else {
                    std::cout << "⚠️  Task '" << task_name << "' not found in cases/" << std::endl;
                    std::cout << "Starting interactive menu...\n" << std::endl;
                }
            }
            
            // Режим 3: Интерактивное меню
            if (config_file.empty()) {
                config_file = interactiveMenu(available_cases);
                
                if (config_file.empty()) {
                    return 0;
                }
                
                // Сохраняем выбор в task.name
                auto it = std::find_if(available_cases.begin(), available_cases.end(),
                                      [&config_file](const CaseInfo& c) { return c.path == config_file; });
                if (it != available_cases.end()) {
                    writeTaskName(it->name);
                    std::cout << "\n💾 Saved to task.name: " << it->name << std::endl;
                }
            }
        }
        
        // Проверяем существование файла
        if (!fs::exists(config_file)) {
            std::cerr << "❌ Error: Configuration file not found: " << config_file << std::endl;
            return 1;
        }
        
        std::cout << std::endl;
        
        // Читаем конфигурацию
        lbm::CaseConfig config = lbm::ConfigReader::readFromFile(config_file);
        
        // Строим и запускаем задачу
        lbm::CaseBuilder builder(config);
        builder.run();
        
        std::cout << "\n✓ Simulation completed successfully!" << std::endl;
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "\n❌ Error: " << e.what() << std::endl;
        return 1;
    }
}

