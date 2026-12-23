// Includes
#include "../../../Entity.h"
#include "../../../plugin.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

// Defines
// - Standard plugin info defines
#define CPLUGIN__NAME "dev-test"
#define CPLUGIN__MAJOR_V 0
#define CPLUGIN__MINOR_V 1
#define CPLUGIN__PATCH 0

// - Exit codes
//   - CPlugin_init
#define EXIT_CODE__HANDLE_NULL -1
#define EXIT_CODE__NTMREG_NULL -2
#define EXIT_CODE__NTMREGSIZE_ZERO -3

//   - CPlugin_main
#define EXIT_CODE__INTERFACE_NULL -4
#define EXIT_CODE__EXITFLAG_NULL -5
#define EXIT_CODE__ENTITY_NULL -6
#define EXIT_CODE__NEURONCOUNT_ZERO -7
#define EXIT_CODE__NEURONS_NULL -8
#define EXIT_CODE__NTM_INVALID -9
#define EXIT_CODE__NTMGEN_NTM_INVALID -10

// - Short versions
#define NEURAL_NETWORK ((NeuralNetwork*)((EM_Entity*)interface->entity)->data)
#define INPUT ((Input*)((EM_Entity*)interface->entity)->input)
#define INPUT_COUNT ((int)((EM_Entity*)interface->entity)->inputCount)
#define OUTPUT ((Output*)((EM_Entity*)interface->entity)->output)
#define OUTPUT_COUNT ((int)((EM_Entity*)interface->entity)->outputCount)

// Neuron Input
typedef struct _Input_ {
	double input; // Input current
	void* target; // Target neuron for the input
} Input;

// Neuron Output
typedef struct _Output_ {
	void* source;  // Source neuron
	double output; // Output current
} Output;

// Neurotransmitter
typedef struct _Neurotransmitter_ {
	void* value;        // Pointer to the transmitters value
	void* dynamicValue; // Table of dynamic values (like the effect strength table for dopamine)
} Neurotransmitter;

typedef Neurotransmitter Ntm;

// Neurotransmitter Generator
typedef struct _NeurotransmitterGenerator_ {
	double genRate;    // How fast new neurotransmitter are generated
	uint transmitter;  // Which neurotransmitter is generated
	void (*customGen)( // Custom neurotransmitter generation
		...            // Variable number of arguments
	);
} NeurotransmitterGenerator;

typedef NeurotransmitterGenerator NtmGen;

// Registry Table for Neurotransmitters
typedef struct _NeurotransmitterRegistryTable_ {
	uint id;                       // ID for the neurotransmitter
	char* name;                    // Name for the neurotransmitter
	void* defaultStaticValue;      // Default static value (like the effect strength table for dopamine)
	void (*applyFunc)(             // The function to apply the neuro transmitter
		void* neuralNetwork,       // Neural network
		unsigned long long neuron, // Target neuron
		Ntm* ntm                   // Neurotransmitter
	);
	void (*genNtm)(                // Function to generate the neurotransmitter (can be overwritten by (*customGen)(...) in Ntm)
		void* neuralNetwork,       // Neural Network
		unsigned long long neuron, // Target neuron
		Ntm* ntm,                  // Neurotransmitter
		NtmGen* ntmGen             // Neurotransmitter Generator
	);
} NeurotransmitterRegistryTable;

typedef NeurotransmitterRegistryTable NtmReg;

// Neuron
typedef struct _Neuron_ {
	double input;                   // Input current
	void** output;                  // Neuron pointer array for outputs
	double* synapticStrength;       // Strength of the connections
	unsigned long long outputCount; // Number of outputs
	Ntm* ntm;                       // Neurotransmitters
	int ntmCount;                   // Neurotransmitter count
	NtmGen* ntmGens;                // Neurotransmitter generators
	int ntmGenCount;                // Neurotransmitter generator count
	double tau;                     // Leak intensity
	double V;                       // Membrane potential
	double V_threshold;             // Membrane threshold
	double V_rest;                  // Membrane resting potential
	double V_reset;                 // Membrane reset potential
	clock_t now, then;              // Delta time variables
	double shutdownDeltaTime;       // Delta time from before the shutdown
	double restTime;                // Reset time
	bool resetFlag;                 // Reset flag
} Neuron;

// Neural Network
typedef struct _NeuralNetwork_ {
	void* ntmHandle;                       // Neurotransmitter register handle
	char* ntmRegPlugin;                    // Neurotransmitter register plugin
	NeurotransmitterRegistryTable* ntmReg; // Neurotransmitter register
	int ntmRegSize;                        // Size of the neurotransmitter register plus 1
	Neuron* neurons;                       // Array of neurons
	unsigned long long neuronCount;        // Number of neurons plus 1
} NeuralNetwork;
