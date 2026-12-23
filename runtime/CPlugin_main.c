#include "CPlugin.h"
#include "CPlugin_init.c"
#include "CPlugin_destroy.c"

int CPlugin_main(PluginInterface* interface) {
	// Security check
	if(interface == NULL) {
		fprintf(
			stderr,
			"[%s V%d.%d.%d][Inst: ?] FATAL ERROR: interface is NULL.\n    Exit code: %d\n",
			CPLUGIN__NAME, CPLUGIN__MAJOR_V, CPLUGIN__MINOR_V, CPLUGIN__PATCH,
			EXIT_CODE__INTERFACE_NULL
		);
		return EXIT_CODE__INTERFACE_NULL; // interface is NULL
	}
	if(interface->entity == NULL) {
		fprintf(
			stderr,
			"[%s V%d.%d.%d][Inst: ?] FATAL ERROR: interface->entity is NULL.\n    Exit code: %d\n",
			CPLUGIN__NAME, CPLUGIN__MAJOR_V, CPLUGIN__MINOR_V, CPLUGIN__PATCH,
			EXIT_CODE__ENTITY_NULL
		);
		return EXIT_CODE__ENTITY_NULL; // interface->entity is NULL
	}
	if(interface->exitFlag == NULL) {
		fprintf(
			stderr,
			"[%s V%d.%d.%d][Inst: %s] FATAL ERROR: interface->exitFlag is NULL.\n    Exit code: %d\n",
			CPLUGIN__NAME, CPLUGIN__MAJOR_V, CPLUGIN__MINOR_V, CPLUGIN__PATCH, ((EM_Entity*)interface->entity)->name,
			EXIT_CODE__EXITFLAG_NULL
		);
		return EXIT_CODE__EXITFLAG_NULL; // interface->exitFlag is NULL
	}

	if(NEURAL_NETWORK->neuronCount < 1) {
		fprintf(
			stderr,
			"[%s V%d.%d.%d][Inst: %s] FATAL ERROR: Model doesn't have neurons.\n    Exit code: %d\n",
			CPLUGIN__NAME, CPLUGIN__MAJOR_V, CPLUGIN__MINOR_V, CPLUGIN__PATCH, ((EM_Entity*)interface->entity)->name,
			EXIT_CODE__NEURONCOUNT_ZERO
		);
		return EXIT_CODE__NEURONCOUNT_ZERO; // NEURAL_NETWORK->neuronCount is zero
	}
	if(NEURAL_NETWORK->neurons == NULL) {
		fprintf(
			stderr,
			"[%s V%d.%d.%d][Inst: %s] FATAL ERROR: NEURAL_NETWORK->neurons is NULL.\n    Exit code: %d\n",
			CPLUGIN__NAME, CPLUGIN__MAJOR_V, CPLUGIN__MINOR_V, CPLUGIN__PATCH, ((EM_Entity*)interface->entity)->name,
			EXIT_CODE__NEURONS_NULL
		);
		return EXIT_CODE__NEURONS_NULL; // NEURAL_NETWORK->neurons is NULL
	}

	// Init neurotransmitters
	{
		int r = CPlugin_init(interface, NEURAL_NETWORK->ntmRegPlugin);
		if(r != 0) {
			return r;
		}
	}

	// Main loop
	// - Variables
	double deltaTime = 0.0;

	// - deltaTime setup
	NEURAL_NETWORK->neurons[0].then = clock();
	for(int n = 1; n < NEURAL_NETWORK->neuronCount; n++) {
		NEURAL_NETWORK->neurons[n].then = NEURAL_NETWORK->neurons[0].then;
	}

	// Process neurons
	while(!(*(interface->exitFlag))) {
		// - Fetch input from the Entity
		for(int i = 0; i < INPUT_COUNT; i++) {
			((Neuron*)INPUT[i].target)->input += INPUT[i].input;
			INPUT[i].input = 0.0;
		}

		// - Update neuron
		for(int n = 0; n < NEURAL_NETWORK->neuronCount; n++) {
			// Get deltaTime
			NEURAL_NETWORK->neurons[n].now = clock();
			deltaTime = (double)(NEURAL_NETWORK->neurons[n].now - NEURAL_NETWORK->neurons[n].then) / (double)CLOCKS_PER_SEC;

			// - Resolve Neurotransmitters
			for(int t = 0; t < NEURAL_NETWORK->neurons[n].ntmCount; t++) {
				if(t >= NEURAL_NETWORK->ntmRegSize) {
					fprintf(
						stderr,
						"[%s V%d.%d.%d][Inst: %s] FATAL ERROR: Invalid neurotransmitter.\n    Exit code: %d\n",
						CPLUGIN__NAME, CPLUGIN__MAJOR_V, CPLUGIN__MINOR_V, CPLUGIN__PATCH, ((EM_Entity*)interface->entity)->name,
						EXIT_CODE__NTM_INVALID
					);
					CPlugin_destroy(interface);
					return EXIT_CODE__NTM_INVALID; // Invalid neurotransmitter
				}
				NEURAL_NETWORK->ntmReg[t].applyFunc(
					NEURAL_NETWORK,
					n,
					&(NEURAL_NETWORK->neurons[n].ntm[t])
				);
			}

			// - Resolve Neurotransmitter Generators
			for(int tg = 0; tg < NEURAL_NETWORK->neurons[n].ntmGenCount; tg++) {
				if(NEURAL_NETWORK->neurons[n].ntmGens[tg].transmitter >= NEURAL_NETWORK->ntmRegSize) {
					fprintf(
						stderr,
						"[%s V%d.%d.%d][Inst: %s] FATAL ERROR: Invalid neurotransmitter to generate.\n    Exit code: %d\n",
						CPLUGIN__NAME, CPLUGIN__MAJOR_V, CPLUGIN__MINOR_V, CPLUGIN__PATCH, ((EM_Entity*)interface->entity)->name,
						EXIT_CODE__NTMGEN_NTM_INVALID
					);
					CPlugin_destroy(interface);
					return EXIT_CODE__NTMGEN_NTM_INVALID; // Invalid neurotransmitter
				}
				if(NEURAL_NETWORK->neurons[n].ntmGens[tg].customGen != NULL) {
					NEURAL_NETWORK->neurons[n].ntmGens[tg].customGen(
						NEURAL_NETWORK,
						n,
						&(NEURAL_NETWORK->neurons[n].ntm[NEURAL_NETWORK->neurons[n].ntmGens[tg].transmitter]),
						&(NEURAL_NETWORK->neurons[n].ntmGens[tg])
					);
				}
				else {
					NEURAL_NETWORK->ntmReg[NEURAL_NETWORK->neurons[n].ntmGens[tg].transmitter].genNtm(
						NEURAL_NETWORK,
						n,
						&(NEURAL_NETWORK->neurons[n].ntm[NEURAL_NETWORK->neurons[n].ntmGens[tg].transmitter]),
						&(NEURAL_NETWORK->neurons[n].ntmGens[tg])
					);
				}
			}
			
			// Update .resetFlag
			if(deltaTime >= NEURAL_NETWORK->neurons[n].restTime) {
				NEURAL_NETWORK->neurons[n].resetFlag = false;
			}

			// Check if the neuron is resting
			if(NEURAL_NETWORK->neurons[n].resetFlag) {
				continue;
			}
			else {
				// Calculate membrane potential
				NEURAL_NETWORK->neurons[n].V += (deltaTime / NEURAL_NETWORK->neurons[n].tau) * (-(NEURAL_NETWORK->neurons[n].V - NEURAL_NETWORK->neurons[n].V_rest) + NEURAL_NETWORK->neurons[n].input);
				NEURAL_NETWORK->neurons[n].input = 0.0;

				if(NEURAL_NETWORK->neurons[n].V < NEURAL_NETWORK->neurons[n].V_rest) {
					NEURAL_NETWORK->neurons[n].V = NEURAL_NETWORK->neurons[n].V_rest;
				}

				if(NEURAL_NETWORK->neurons[n].V > NEURAL_NETWORK->neurons[n].V_threshold) {
					if(NEURAL_NETWORK->neurons[n].outputCount > 0) {
						double temp = NEURAL_NETWORK->neurons[n].V / (double)NEURAL_NETWORK->neurons[n].outputCount;
						for(int o = 0; o < NEURAL_NETWORK->neurons[n].outputCount; o++) {
							((Neuron*)((Neuron**)NEURAL_NETWORK->neurons[n].output)[o])->input += (temp * NEURAL_NETWORK->neurons[n].synapticStrength[o]);
						}
					}
					NEURAL_NETWORK->neurons[n].V = NEURAL_NETWORK->neurons[n].V_reset;
					NEURAL_NETWORK->neurons[n].resetFlag = true;
				}
				NEURAL_NETWORK->neurons[n].then = NEURAL_NETWORK->neurons[n].now;
			}
		}

		// - Update output
		for(int o = 0; o < OUTPUT_COUNT; o++) {
			OUTPUT[o].output = ((Neuron*)OUTPUT[o].source)->V;
		}
	}

	// Return normally
	CPlugin_destroy(interface);
	return 0;
}
