#ifndef __COMMAND_FACTORY_H__
#define __COMMAND_FACTORY_H__

#include "command.h"

class CommandFactory {
private:
public:
    CommandFactory();

    Command create();
};

#endif  // __COMMAND_FACTORY_H__
