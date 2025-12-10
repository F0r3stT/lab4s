#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <clocale>

using namespace std;

const int PHILOSOPHER_COUNT = 5;

enum ForkState {
    STATE_FORK_FREE,
    STATE_FORK_LEFT,
    STATE_FORK_RIGHT
};

enum ServantState {
    STATE_SERVANT_IDLE,
    STATE_SERVANT_REQUEST
};

enum PhilosopherState {
    STATE_PHIL_THINK,
    STATE_PHIL_HUNGRY,
    STATE_PHIL_EATING
};

struct BlockNode {
    int id;
    ForkState current_fork;
    ForkState next_fork;
    
    ServantState current_servant;
    ServantState next_servant;
    
    PhilosopherState current_phil;
    PhilosopherState next_phil;
    
    bool signal_x5_want_eat;
    bool signal_y1_can_eat;
};

// Инициализация начальных значений системы
void initialize_system(BlockNode (&nodes)[PHILOSOPHER_COUNT]) {
    int index = 0;
    for (auto &node : nodes) {
        node.id = index++;
        node.current_fork = STATE_FORK_FREE;
        node.next_fork = STATE_FORK_FREE;
        node.current_servant = STATE_SERVANT_IDLE;
        node.next_servant = STATE_SERVANT_IDLE;
        node.current_phil = STATE_PHIL_THINK;
        node.next_phil = STATE_PHIL_THINK;
        node.signal_x5_want_eat = false;
        node.signal_y1_can_eat = false;
    }
}

// Логика поведения философа (думает, хочет есть, ест)
void process_philosopher_logic(BlockNode &node) {
    if (node.current_phil == STATE_PHIL_THINK) {
        if ((rand() % 100) < 40) {
            node.next_phil = STATE_PHIL_HUNGRY;
            node.signal_x5_want_eat = true;
        } else {
            node.next_phil = STATE_PHIL_THINK;
            node.signal_x5_want_eat = false;
        }
    }
    else if (node.current_phil == STATE_PHIL_HUNGRY) {
        node.next_phil = STATE_PHIL_HUNGRY;
        node.signal_x5_want_eat = true; 
    }
    else if (node.current_phil == STATE_PHIL_EATING) {
        if ((rand() % 100) < 50) {
            node.next_phil = STATE_PHIL_THINK;
            node.signal_x5_want_eat = false;
        } else {
            node.next_phil = STATE_PHIL_EATING;
            node.signal_x5_want_eat = true;
        }
    }
}

// Логика автомата вилки с приоритетом левого соседа
void process_fork_logic(BlockNode &node, bool request_from_left, bool request_from_internal) {
    switch (node.current_fork) {
        case STATE_FORK_FREE:
            if (request_from_left) {
                node.next_fork = STATE_FORK_LEFT;
            } 
            else if (request_from_internal) {
                node.next_fork = STATE_FORK_RIGHT;
            } 
            else {
                node.next_fork = STATE_FORK_FREE;
            }
            break;

        case STATE_FORK_LEFT:
            if (!request_from_left) {
                node.next_fork = STATE_FORK_FREE;
            } else {
                node.next_fork = STATE_FORK_LEFT;
            }
            break;

        case STATE_FORK_RIGHT:
            if (!request_from_internal) {
                node.next_fork = STATE_FORK_FREE;
            } else {
                node.next_fork = STATE_FORK_RIGHT;
            }
            break;
    }
}

// Логика поведения слуги (запрос вилок и разрешение есть)
void process_servant_logic(BlockNode &node, bool has_left_fork, bool has_right_fork) {
    bool input_x5 = node.signal_x5_want_eat;
    bool input_x6 = has_left_fork && has_right_fork;
    
    node.signal_y1_can_eat = false;

    if (node.current_servant == STATE_SERVANT_IDLE) {
        if (input_x5) {
            node.next_servant = STATE_SERVANT_REQUEST;
        } else {
            node.next_servant = STATE_SERVANT_IDLE;
        }
    }
    else if (node.current_servant == STATE_SERVANT_REQUEST) {
        if (!input_x5) {
            node.next_servant = STATE_SERVANT_IDLE;
        }
        else if (input_x6) {
            node.signal_y1_can_eat = true;
            node.next_servant = STATE_SERVANT_REQUEST;
        }
        else {
            node.next_servant = STATE_SERVANT_REQUEST;
        }
    }
}

// Обновление состояния философа при получении разрешения от слуги
void update_philosopher_state(BlockNode &node) {
    if (node.signal_y1_can_eat && node.current_phil == STATE_PHIL_HUNGRY) {
        node.next_phil = STATE_PHIL_EATING;
    }
}

// Вывод разделительной линии
void print_separator() {
    cout << string(80, '-') << endl;
}

// Вывод текущего состояния системы на русском языке
void print_system_state(const BlockNode (&nodes)[PHILOSOPHER_COUNT], int step) {
    cout << "ШАГ: " << step << endl;
    cout << "ID | ФИЛОСОФ      | СЛУГА     | ВИЛКА" << endl;
    print_separator();
    
    for (const auto &node : nodes) {
        cout << " " << node.id << " | ";
        
        string p_str = "НЕИЗВЕСТНО";
        if (node.current_phil == STATE_PHIL_THINK) p_str = "ДУМАЕТ      ";
        else if (node.current_phil == STATE_PHIL_HUNGRY) p_str = "ГОЛОДЕН     ";
        else if (node.current_phil == STATE_PHIL_EATING) p_str = "ЕСТ!!!      ";
        cout << p_str << " | ";
        
        string s_str = "ЖДЕТ";
        if (node.current_servant == STATE_SERVANT_IDLE) s_str = "Свободен  ";
        else if (node.current_servant == STATE_SERVANT_REQUEST) s_str = "Запрос    ";
        cout << s_str << " | ";
        
        string f_str = "Свободна";
        if (node.current_fork == STATE_FORK_FREE) f_str = "Общая (Свободна)";
        else if (node.current_fork == STATE_FORK_LEFT) f_str = "<< У соседа (Слева)";
        else if (node.current_fork == STATE_FORK_RIGHT) f_str = "Внутри >> (Справа)";
        cout << f_str << endl;
    }
    print_separator();
    cout << endl;
}

int main() {
    srand(static_cast<unsigned int>(time(0)));

    BlockNode nodes[PHILOSOPHER_COUNT];
    initialize_system(nodes);
    
    int steps_count = 0;
    cout << "Задача об обедающих философах: Автоматная модель (Приоритет)" << endl;
    cout << "Введите количество шагов симуляции (целое число > 0): ";
    
    if (!(cin >> steps_count) || steps_count <= 0) {
        cout << "Ошибка: Некорректные данные. Пожалуйста, введите положительное число." << endl;
        return 1;
    }

    print_separator();
    cout << "Начальное состояние:" << endl;
    print_system_state(nodes, 0);

    for (int step = 1; step <= steps_count; ++step) {
        
        for (auto &node : nodes) {
            process_philosopher_logic(node);
        }

        for (int i = 0; i < PHILOSOPHER_COUNT; ++i) {
            int left_neighbor_idx = (i - 1 + PHILOSOPHER_COUNT) % PHILOSOPHER_COUNT;
            int internal_idx = i;

            bool req_left = (nodes[left_neighbor_idx].current_servant == STATE_SERVANT_REQUEST);
            bool req_internal = (nodes[internal_idx].current_servant == STATE_SERVANT_REQUEST);
            
            process_fork_logic(nodes[i], req_left, req_internal);
        }

        for (int i = 0; i < PHILOSOPHER_COUNT; ++i) {
            int right_neighbor_idx = (i + 1) % PHILOSOPHER_COUNT;
            
            bool have_my_fork = (nodes[i].current_fork == STATE_FORK_RIGHT);
            bool have_right_fork = (nodes[right_neighbor_idx].current_fork == STATE_FORK_LEFT);
            
            process_servant_logic(nodes[i], have_my_fork, have_right_fork);
        }

        for (auto &node : nodes) {
            update_philosopher_state(node);
            
            node.current_fork = node.next_fork;
            node.current_servant = node.next_servant;
            node.current_phil = node.next_phil;
        }

        print_system_state(nodes, step);
    }

    cout << "Симуляция успешно завершена." << endl;
    return 0;
}