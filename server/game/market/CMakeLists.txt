target_sources(taller_server_lib
    PRIVATE
    # .cpp files
    market.cpp
    market_chat.cpp
    market_command.cpp
    market_prices.cpp
    merchant_rules.cpp
    price_calculator.cpp
    product_names.cpp
    merchant_names.cpp
    merchant_rules.cpp

    PUBLIC
    # .h files
    market.h
    market_chat.h
    market_command.h
    market_prices.h
    merchant_rules.h
    price_calculator.h
    product_names.h
    merchant_names.h
)
