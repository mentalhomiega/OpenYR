# The protocol file is compiled straight into the harness; it holds no engine code.

opents_add_test(AgentProtocol
    NAME agentprotocol
    SOURCES agentprotocoltest.cpp
    ENGINE
        agentprotocol.cpp
)
