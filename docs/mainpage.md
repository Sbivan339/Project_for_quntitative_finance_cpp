# Движок для бэктестинга торговых стратегий

Библиотека моделирует торговлю одним инструментом по ценам закрытия. Сигнал задаёт позицию на следующем наблюдении. Учёт денег, актива и комиссии одинаков для всех стратегий.

## Сравнение двух стратегий

В этом примере каждый прогон начинается с 1 000 денежных единиц, комиссия равна нулю.

```cpp
#include "backtest/backtester.hpp"

const std::vector<double> prices{100, 110, 200, 220};
const backtest::ExecutionConfig account{1000, 0};

const auto crossover = backtest::run_strategy(prices, backtest::moving_average_cross(1, 2), account);
const auto holding = backtest::run_strategy(prices, backtest::buy_and_hold, account);
```

У первой стратегии одна покупка по 200 и итоговый капитал 1 100. У второй — одна покупка по 110 и капитал 2 000. В каждом результате доступны кривая капитала, журнал сделок, доходность и максимальная просадка.

## Своя стратегия

Функция получает очередное закрытие и возвращает целевую позицию. Например, следующее правило покупает при цене ниже 100 и переходит в деньги при цене от 100. Сделка исполняется на шаг позже.

```cpp
const auto below_100 = [](double close) {
    return close < 100 ? backtest::Position::Long : backtest::Position::Cash;
};
const auto result = backtest::run_strategy({90, 100, 150}, below_100, {1000, 0});
```

Описание функций и типов доступно в пространстве имён @ref backtest. Раздел **Related Pages** содержит требования и устройство расчёта. Команды сборки, запуска и формат CSV приведены в [README](https://github.com/Sbivan339/Project_for_quntitative_finance_cpp).
