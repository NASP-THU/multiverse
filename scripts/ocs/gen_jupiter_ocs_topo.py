#!/usr/bin/env python3
"""
Google Jupiter Direct-Connect Network Topology Generator

This script generates a Jupiter datacenter network topology with OCS (Optical Circuit Switch)
support, following the format specified in the GAND4LLM project.

Jupiter Architecture:
- ToR switches connect to compute hosts (GPU nodes)
- Multiple ToR switches form an aggregation block
- Aggregation blocks connect to spine switches
- Spine switches are interconnected via OCS for optical circuit switching
"""

import argparse
import json
import sys
from typing import Dict, List, Tuple, Any


class JupiterTopologyGenerator:
    """Generator for Jupiter direct-connect network topology with OCS support."""
    
    def __init__(self, config: Dict[str, Any]):
        """
        Initialize the topology generator with configuration.
        
        Args:
            config: Dictionary containing topology parameters
        """
        self.config = config
        self.nodes = []
        self.links = []
        self.switches = []
        self.ocs_nodes = []
        self.ocs_links = []
        
        # Node ID allocation
        self.gpu_start_id = 0
        self.tor_start_id = 0
        self.spine_start_id = 0
        self.ocs_start_id = 0
        
    def generate(self):
        """Generate the complete Jupiter topology."""
        self._allocate_node_ids()
        self._generate_hosts_and_tors()
        self._generate_spine_layer()
        self._generate_ocs_connections()
        
    def _allocate_node_ids(self):
        """Allocate node IDs for different layers."""
        num_gpus = self.config['num_hosts'] * self.config['gpu_per_host']
        num_tor = self.config['num_tor_switches']
        num_spine = self.config['num_spine_switches']
        
        self.gpu_start_id = 0
        self.tor_start_id = num_gpus
        self.spine_start_id = self.tor_start_id + num_tor
        self.ocs_start_id = self.spine_start_id + num_spine
        
    def _generate_hosts_and_tors(self):
        """Generate GPU hosts and their connections to ToR switches."""
        num_hosts = self.config['num_hosts']
        gpu_per_host = self.config['gpu_per_host']
        hosts_per_tor = self.config['hosts_per_tor']
        bw = self.config['host_to_tor_bw']
        latency = self.config['latency']
        loss_rate = self.config['loss_rate']
        
        # Generate links from GPU nodes to ToR switches
        for host_idx in range(num_hosts):
            tor_idx = host_idx // hosts_per_tor
            tor_id = self.tor_start_id + tor_idx
            
            # Add ToR switch to switches list if not already added
            if tor_id not in self.switches:
                self.switches.append(tor_id)
            
            # Each GPU in the host connects to the ToR
            for gpu_idx in range(gpu_per_host):
                gpu_id = self.gpu_start_id + host_idx * gpu_per_host + gpu_idx
                
                # Create bidirectional link
                self.links.append({
                    'src': gpu_id,
                    'dst': tor_id,
                    'bandwidth': bw,
                    'latency': latency,
                    'loss_rate': loss_rate,
                    'weight': 100,
                    'type': 'ETH'
                })
    
    def _generate_spine_layer(self):
        """Generate spine layer connections from ToR to Spine switches."""
        num_tor = self.config['num_tor_switches']
        num_spine = self.config['num_spine_switches']
        num_agg_blocks = self.config['num_agg_blocks']
        tors_per_agg = self.config['tors_per_agg_block']
        bw = self.config['tor_to_spine_bw']
        latency = self.config['latency']
        loss_rate = self.config['loss_rate']
        
        # Add all spine switches to switches list
        for spine_idx in range(num_spine):
            spine_id = self.spine_start_id + spine_idx
            if spine_id not in self.switches:
                self.switches.append(spine_id)
        
        # Connect each ToR to spine switches based on aggregation block structure
        for agg_block_idx in range(num_agg_blocks):
            # Get ToRs in this aggregation block
            tor_start = agg_block_idx * tors_per_agg
            tor_end = tor_start + tors_per_agg
            
            for tor_offset in range(tors_per_agg):
                tor_id = self.tor_start_id + tor_start + tor_offset
                
                spine_id = self.spine_start_id + agg_block_idx
                # In Jupiter, each ToR connects to one spine switch
                
                self.links.append({
                    'src': tor_id,
                    'dst': spine_id,
                    'bandwidth': bw,
                    'latency': latency,
                    'loss_rate': loss_rate,
                    'weight': 100,
                    'type': 'ETH'
                })
    
    def _generate_ocs_connections(self):
        """Generate OCS nodes and their connections to spine switches."""
        num_ocs = self.config['num_ocs']
        ocs_ports = self.config['ocs_ports']
        num_spine = self.config['num_spine_switches']
        bw = self.config['ocs_link_bw']
        latency = self.config['latency']
        loss_rate = self.config['loss_rate']
        
        # Create OCS nodes
        for ocs_idx in range(num_ocs):
            ocs_id = self.ocs_start_id + ocs_idx
            
            # Port mapping: simple sequential mapping for demonstration
            # In real Jupiter, this would be dynamically reconfigurable
            port_mapping = []
            for i in range(ocs_ports):
                port_mapping.append((i+1) % ocs_ports)
            
            self.ocs_nodes.append({
                'id': ocs_id,
                'ports': ocs_ports,
                'port_mapping': port_mapping
            })
            
            # Connect spine switches to OCS ports
            # Each spine connects to each OCS for redundancy
            for spine_idx in range(min(num_spine, ocs_ports)):
                spine_id = self.spine_start_id + spine_idx
                ocs_port = spine_idx % ocs_ports
                
                self.ocs_links.append({
                    'src_node': spine_id,
                    'src_port': -1,  # -1 indicates electrical switch side
                    'dst_node': ocs_id,
                    'dst_port': ocs_port,
                    'bandwidth': bw,
                    'latency': latency,
                    'loss_rate': loss_rate
                })
    
    def get_topology_data(self) -> Dict[str, Any]:
        """
        Get the generated topology data.
        
        Returns:
            Dictionary containing all topology information
        """
        return {
            'nodes': self.nodes,
            'links': self.links,
            'switches': self.switches,
            'ocs_nodes': self.ocs_nodes,
            'ocs_links': self.ocs_links,
            'config': self.config
        }


def get_default_config() -> Dict[str, Any]:
    """
    Get default configuration for Jupiter topology.
    
    Returns:
        Default configuration dictionary
    """
    return {
        'num_hosts': 16,
        'gpu_per_host': 2,
        'gpu_type': 'H100',
        'num_tor_switches': 8,
        'hosts_per_tor': 2,
        'num_agg_blocks': 4,
        'tors_per_agg_block': 2,
        'num_spine_switches': 4,
        'num_ocs': 2,
        'ocs_ports': 4,
        'host_to_tor_bw': '100Gbps',
        'tor_to_spine_bw': '100Gbps',
        'ocs_link_bw': '400Gbps',
        'latency': '1000ns',
        'loss_rate': 0.0
    }


def parse_config(config_path: str = None, args: argparse.Namespace = None) -> Dict[str, Any]:
    """
    Parse configuration from JSON file or command line arguments.
    
    Args:
        config_path: Path to JSON configuration file
        args: Command line arguments
        
    Returns:
        Configuration dictionary
    """
    # Start with default configuration
    config = get_default_config()
    
    # Load from JSON file if provided
    if config_path:
        try:
            with open(config_path, 'r') as f:
                file_config = json.load(f)
                config.update(file_config)
        except FileNotFoundError:
            print(f"Warning: Config file {config_path} not found, using defaults")
        except json.JSONDecodeError as e:
            print(f"Error parsing config file: {e}")
            sys.exit(1)
    
    # Override with command line arguments if provided
    if args:
        for key, value in vars(args).items():
            if value is not None and key not in ['config', 'output']:
                config[key] = value
    
    # Validate configuration
    validate_config(config)
    
    return config


def validate_config(config: Dict[str, Any]):
    """
    Validate configuration parameters.
    
    Args:
        config: Configuration dictionary to validate
        
    Raises:
        ValueError: If configuration is invalid
    """
    required_keys = [
        'num_hosts', 'gpu_per_host', 'gpu_type', 'num_tor_switches',
        'num_spine_switches', 'num_ocs', 'ocs_ports'
    ]
    
    for key in required_keys:
        if key not in config:
            raise ValueError(f"Missing required configuration key: {key}")
    
    # Validate consistency
    if config['num_hosts'] % config['hosts_per_tor'] != 0:
        raise ValueError("num_hosts must be divisible by hosts_per_tor")
    
    if config['num_tor_switches'] != config['num_hosts'] // config['hosts_per_tor']:
        print(f"Warning: num_tor_switches adjusted to {config['num_hosts'] // config['hosts_per_tor']}")
        config['num_tor_switches'] = config['num_hosts'] // config['hosts_per_tor']
    
    if config['num_tor_switches'] % config['num_agg_blocks'] != 0:
        raise ValueError("num_tor_switches must be divisible by num_agg_blocks")


def write_topology_file(topology_data: Dict[str, Any], output_path: str):
    """
    Write topology to file in the required format.
    
    Format specification:
    Line 1: num_nodes gpu_num_per_host num_nvs_switches num_switches num_links gpu_type host_num
    Line 2: switch_ids (space separated)
    Line 3+: links (src dst bandwidth latency loss_rate weight type)
    OCS section:
      - OCS:
      - num_ocs num_ocs_links
      - For each OCS: ocs_id num_ports port_mapping_list
      - For each OCS link: node_id port_id ocs_id ocs_port bandwidth latency loss_rate
    
    Args:
        topology_data: Generated topology data
        output_path: Output file path
    """
    config = topology_data['config']
    links = topology_data['links']
    switches = sorted(topology_data['switches'])
    ocs_nodes = topology_data['ocs_nodes']
    ocs_links = topology_data['ocs_links']
    
    # Calculate parameters
    num_gpus = config['num_hosts'] * config['gpu_per_host']
    num_hosts = config['num_hosts']
    num_switches = len(switches)
    num_links = len(links)
    gpu_type = config['gpu_type']
    num_nvs_switches = 0  # No NVSwitch in this topology
    
    with open(output_path, 'w') as f:
        # Line 1: Header
        f.write(f"{num_gpus + num_switches} {config['gpu_per_host']} {num_nvs_switches} ")
        f.write(f"{num_switches} {num_links} {gpu_type} {num_hosts}\n")
        
        # Line 2: Switch IDs
        f.write(' '.join(map(str, switches)) + '\n')
        
        # Lines 3+: Links
        for link in links:
            f.write(f"{link['src']} {link['dst']} {link['bandwidth']} {link['latency']} ")
            f.write(f"{link['loss_rate']:.3f} {link['weight']} {link['type']}\n")
        
        # OCS section
        if ocs_nodes:
            f.write("OCS:\n")
            f.write(f"{len(ocs_nodes)} {len(ocs_links)}\n")
            
            # OCS node definitions
            for ocs_node in ocs_nodes:
                f.write(f"{ocs_node['id']} {ocs_node['ports']} ")
                f.write(' '.join(map(str, ocs_node['port_mapping'])) + '\n')
            
            # OCS links
            for ocs_link in ocs_links:
                f.write(f"{ocs_link['src_node']} {ocs_link['src_port']} ")
                f.write(f"{ocs_link['dst_node']} {ocs_link['dst_port']} {ocs_link['bandwidth']} {ocs_link['latency']} ")
                f.write(f"{ocs_link['loss_rate']:.3f}\n")


def main():
    """Main entry point for the topology generator."""
    parser = argparse.ArgumentParser(
        description='Generate Google Jupiter Direct-Connect Network Topology',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # Generate using config file
  python gen_jupiter_topo.py --config jupiter_config.json --output jupiter_topo.txt
  
  # Generate with command line parameters
  python gen_jupiter_topo.py --num_hosts 16 --gpu_per_host 2 --output jupiter_topo.txt
        """
    )
    
    parser.add_argument('--config', type=str, help='Path to JSON configuration file')
    parser.add_argument('--output', type=str, required=True, help='Output topology file path')
    parser.add_argument('--num_hosts', type=int, help='Number of GPU hosts')
    parser.add_argument('--gpu_per_host', type=int, help='Number of GPUs per host')
    parser.add_argument('--gpu_type', type=str, help='GPU type (e.g., H100)')
    parser.add_argument('--num_tor_switches', type=int, help='Number of ToR switches')
    parser.add_argument('--hosts_per_tor', type=int, help='Number of hosts per ToR')
    parser.add_argument('--num_agg_blocks', type=int, help='Number of aggregation blocks')
    parser.add_argument('--tors_per_agg_block', type=int, help='ToRs per aggregation block')
    parser.add_argument('--num_spine_switches', type=int, help='Number of spine switches')
    parser.add_argument('--num_ocs', type=int, help='Number of OCS devices')
    parser.add_argument('--ocs_ports', type=int, help='Ports per OCS')
    parser.add_argument('--host_to_tor_bw', type=str, help='Host to ToR bandwidth (e.g., 100Gbps)')
    parser.add_argument('--tor_to_spine_bw', type=str, help='ToR to Spine bandwidth')
    parser.add_argument('--ocs_link_bw', type=str, help='OCS link bandwidth')
    parser.add_argument('--latency', type=str, help='Link latency (e.g., 1000ns)')
    parser.add_argument('--loss_rate', type=float, help='Packet loss rate')
    
    args = parser.parse_args()
    
    if not args.config and not args.num_hosts:
        parser.error("Either --config or topology parameters must be provided")
    
    # Parse configuration
    config = parse_config(args.config, args)
    
    # Generate topology
    print(f"Generating Jupiter topology with configuration:")
    print(json.dumps(config, indent=2))
    
    generator = JupiterTopologyGenerator(config)
    generator.generate()
    
    # Write to file
    topology_data = generator.get_topology_data()
    write_topology_file(topology_data, args.output)
    
    print(f"\nTopology successfully generated: {args.output}")


if __name__ == '__main__':
    main()

