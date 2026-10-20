#ifndef __COMMAND_FACTORY_H__
#define __COMMAND_FACTORY_H__

#include "command.h"
class CommandFactory {
private:
    // GamesMonitor& monitor; necesario. Si se recibe la request join o create se crea el comando

public:
    //    CommandFactory(GamesMonitor& monitor)

    Command create();
};

#endif  // __COMMAND_FACTORY_H__
