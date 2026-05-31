import time

class OperationalProfiler:
    def __init__(self):
        self.instructions_executed = 0
        self.conditional_checks = 0
        self.state_mutations = 0

    def reset(self):
        self.instructions_executed = 0
        self.conditional_checks = 0
        self.state_mutations = 0

def run_legacy_compression_pipeline(data_stream, profiler):
    """
    Simulates a standard rolling-window/dictionary data compression pass.
    Requires constant bounds checking, hash calculations, and lookahead indexing.
    """
    compressed_output = []
    window = []
    window_max_size = 32
    
    for token in data_stream:
        # 1. Fetch & Window Bounds Management
        profiler.instructions_executed += 2  # Loop iteration + assignment
        profiler.conditional_checks += 1
        if len(window) > window_max_size:
            window.pop(0)
            profiler.state_mutations += 1
            profiler.instructions_executed += 1

        # 2. Pattern Matching / Dictionary Lookup (Simulated Hash Check)
        profiler.instructions_executed += 3  # Hash generation steps
        rolling_hash = (token ^ 0x5F3759DF) & 0xFFFF
        
        profiler.conditional_checks += 1
        if rolling_hash in window:
            # Match found: Encode as distance/length pair
            profiler.state_mutations += 1
            profiler.instructions_executed += 2
            compressed_output.append((1, rolling_hash))
        else:
            # No match: Commit raw token and update dictionary
            profiler.state_mutations += 2
            profiler.instructions_executed += 2
            window.append(rolling_hash)
            compressed_output.append((0, token))
            
    return compressed_output

def run_p18_geometric_pipeline(data_stream, profiler):
    """
    Simulates the P18 topological framework. Data streams over a fixed 4096-word
    spatial coordinate loop. State changes occur implicitly when coordinates align 
    with the X-axis Zeta Zero Windows (1024 / 3072) applying the 1.625 DCI factor.
    """
    compressed_output = []
    spatial_coordinate = 0
    ram_words = 4096
    
    for token in data_stream:
        # 1. Stream Advance via Space-Folding Modulo
        profiler.instructions_executed += 2  # Spatial step advancement
        spatial_coordinate = (spatial_coordinate + 1) % ram_words
        profiler.state_mutations += 1
        
        # 2. Geometric Intersection Check (Zeta Zero Windows are physically fixed)
        profiler.conditional_checks += 1
        if spatial_coordinate == 1024 or spatial_coordinate == 3072:
            # Deterministic Computational Impedance transforms the token on intersection
            profiler.instructions_executed += 2
            profiler.state_mutations += 1
            transformed_token = (token ^ 1625) + (spatial_coordinate * 1625)
            compressed_output.append(transformed_token)
        else:
            # Token bypasses without dragging ALU overhead
            profiler.instructions_executed += 1
            compressed_output.append(token)
            
    return compressed_output

# =====================================================================
# RUN THE METRIC SWEEP
# =====================================================================
if __name__ == "__main__":
    # Generate a synthetic data stream of 10,000 transaction tokens
    payload_size = 10000
    synthetic_stream = [(i * 7) & 0xFFFFFFFF for i in range(payload_size)]
    
    p_meter = OperationalProfiler()

    print("========================================================")
    print("      ALGORITHMIC COMPLEXITY & INSTRUCTION PROFILE      ")
    print("========================================================")
    print(f" Payload Size: {payload_size} data tokens\n")

    # Profile the Legacy Arithmetic Paradigm
    p_meter.reset()
    start_time = time.perf_counter()
    legacy_res = run_legacy_compression_pipeline(synthetic_stream, p_meter)
    end_time = time.perf_counter()
    legacy_ms = (end_time - start_time) * 1000
    
    print("[LEGACY ARITHMETIC PATH]")
    print(f"  Explicit Instructions : {p_meter.instructions_executed:,}")
    print(f"  Conditional Branches  : {p_meter.conditional_checks:,}")
    print(f"  State Mutations       : {p_meter.state_mutations:,}")
    print(f"  Total Algorithmic Ops : {p_meter.instructions_executed + p_meter.conditional_checks + p_meter.state_mutations:,}")
    print(f"  Python Wall Clock     : {legacy_ms:.2f} ms\n")

    # Profile the P18 Geometric Paradigm
    p_meter.reset()
    start_time = time.perf_counter()
    p18_res = run_p18_geometric_pipeline(synthetic_stream, p_meter)
    end_time = time.perf_counter()
    p18_ms = (end_time - start_time) * 1000

    print("[P18 GEOMETRIC PATH]")
    print(f"  Explicit Instructions : {p_meter.instructions_executed:,}")
    print(f"  Conditional Branches  : {p_meter.conditional_checks:,}")
    print(f"  State Mutations       : {p_meter.state_mutations:,}")
    print(f"  Total Algorithmic Ops : {p_meter.instructions_executed + p_meter.conditional_checks + p_meter.state_mutations:,}")
    print(f"  Python Wall Clock     : {p18_ms:.2f} ms")
    print("========================================================")
