#include "CPlugin.h"

int CPlugin_destroy(PluginInterface* interface) {
	// Close handle
	dlclose(NEURAL_NETWORK->ntmHandle);
	return 0;
}
