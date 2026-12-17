#include "CPlugin.h"

int CPlugin_init(PluginInterface* interface, char* ntmRegPlugin) {
	// Load neurotransmitter plugins
	// - Open library (ntmRegPlugin)
	NEURAL_NETWORK->ntmHandle = dlopen(ntmRegPlugin, RTLD_LAZY);
	// SECURITY_CHECK
	if(!NEURAL_NETWORK->ntmHandle) {
		fprintf(
			stderr,
			"[%s V%d.%d.%d][Inst: %s][_init] FATAL ERROR: handle is NULL. dlopen: %s\n    Exit code: %d\n",
			CPLUGIN__NAME, CPLUGIN__MAJOR_V, CPLUGIN__MINOR_V, CPLUGIN__PATCH, ((EM_Entity*)interface->entity)->name,
			dlerror(), EXIT_CODE__HANDLE_NULL
		);
		return EXIT_CODE__HANDLE_NULL; // handle is set to NULL
	}

	dlerror(); // Clear previous errors

	// - Load neurotransmitters
	NEURAL_NETWORK->ntmReg = *((NtmReg**)dlsym(NEURAL_NETWORK->ntmHandle, "CPlugin_NtmPlugin__ntmReg"));
	// SECURITY_CHECK
	if(!NEURAL_NETWORK->ntmReg) {
		fprintf(
			stderr,
			"[%s V%d.%d.%d][Inst: %s][_init] FATAL ERROR: ntmReg is NULL. dlsym: %s\n    Exit code: %d\n",
			CPLUGIN__NAME, CPLUGIN__MAJOR_V, CPLUGIN__MINOR_V, CPLUGIN__PATCH, ((EM_Entity*)interface->entity)->name,
			dlerror(), EXIT_CODE__NTMREG_NULL
		);
		dlclose(NEURAL_NETWORK->ntmHandle);
		return EXIT_CODE__NTMREG_NULL; // ntmReg is set to NULL
	}
	NEURAL_NETWORK->ntmRegSize = *((int*)dlsym(NEURAL_NETWORK->ntmHandle, "CPlugin_NtmPlugin__ntmRegSize"));
	if(NEURAL_NETWORK->ntmRegSize <= 0) {
		fprintf(
			stderr,
			"[%s V%d.%d.%d][Inst: %s][_init] FATAL ERROR: ntmRegSize is zero. dlsym: %s\n    Exit code: %d\n",
			CPLUGIN__NAME, CPLUGIN__MAJOR_V, CPLUGIN__MINOR_V, CPLUGIN__PATCH, ((EM_Entity*)interface->entity)->name,
			dlerror(), EXIT_CODE__NTMREGSIZE_ZERO
		);
		dlclose(NEURAL_NETWORK->ntmHandle);
		return EXIT_CODE__NTMREGSIZE_ZERO; // ntmRegSize is set to zero (or lower)
	}

	// Return
	return 0;
}
