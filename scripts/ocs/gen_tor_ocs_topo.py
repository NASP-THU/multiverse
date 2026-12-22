#!/usr/bin/env python3
"""
Two-Layer ToR-OCS Network Topology Generator

This script generates a simplified two-layer datacenter network topology with 
OCS (Optical Circuit Switch) support, following the format specified in the 
GAND4LLM project.

Network Architecture:
- GPU/Host nodes connect to ToR switches (electrical layer)
- ToR switches connect to Core OCS switches (optical layer)
- Full-mesh connectivity: each ToR connects to all OCS devices
"""

import argparse
import json
import sys
from typing import Dict, List, Tuple, Any


class TorOcsTopologyGenerator:
    """Generator for two-layer ToR-OCS network topology."""
    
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
        self.ocs_start_id = 0
        
    def generate(self):
        """Generate the complete two-layer topology."""
        self._allocate_node_ids()
        self._generate_hosts_and_tors()
        self._generate_ocs_connections()
        
    def _allocate_node_ids(self):
        """Allocate node IDs for different layers."""
        num_gpus = self.config['num_hosts'] * self.config['gpu_per_host']
        num_tor = self.config['num_tor_switches']
        
        self.gpu_start_id = 0
        self.tor_start_id = num_gpus
        self.ocs_start_id = self.tor_start_id + num_tor
        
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
    
    def _generate_ocs_connections(self):
        """Generate OCS nodes and full-mesh connections from ToR to OCS."""
        num_ocs = self.config['num_ocs']
        ocs_ports = self.config['ocs_ports']
        num_tor = self.config['num_tor_switches']
        bw = self.config['tor_to_ocs_bw']
        latency = self.config['latency']
        loss_rate = self.config['loss_rate']
        
        # Validate that OCS has enough ports for all ToRs
        if num_tor > ocs_ports:
            print(f"Warning: num_tor ({num_tor}) > ocs_ports ({ocs_ports})")
            print(f"Only first {ocs_ports} ToRs will be connected to each OCS")
        
        # Create OCS nodes with static port mapping
        for ocs_idx in range(num_ocs):
            ocs_id = self.ocs_start_id + ocs_idx
            
            # Static port mapping: circular shift based on OCS index
            # This creates different connection patterns for each OCS
            port_mapping = []
            shift = ocs_idx+1  # Each OCS has a different shift
            for i in range(ocs_ports):
                port_mapping.append((i + shift) % ocs_ports)
            
            self.ocs_nodes.append({
                'id': ocs_id,
                'ports': ocs_ports,
                'port_mapping': port_mapping
            })
            
            # Full-mesh: Each ToR connects to all OCS devices
            for tor_idx in range(min(num_tor, ocs_ports)):
                tor_id = self.tor_start_id + tor_idx
                ocs_port = tor_idx % ocs_ports
                
                self.ocs_links.append({
                    'src_node': tor_id,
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
    Get default configuration for two-layer ToR-OCS topology.
    
    Returns:
        Default configuration dictionary
    """
    return {
        'num_hosts': 16,
        'gpu_per_host': 2,
        'gpu_type': 'H100',
        'num_tor_switches': 8,
        'hosts_per_tor': 2,
        'num_ocs': 2,
        'ocs_ports': 8,
        'host_to_tor_bw': '100Gbps',
        'tor_to_ocs_bw': '400Gbps',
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
        'num_ocs', 'ocs_ports'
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
    
    if config['num_tor_switches'] > config['ocs_ports']:
        print(f"Warning: num_tor_switches ({config['num_tor_switches']}) > ocs_ports ({config['ocs_ports']})")
        print(f"Not all ToRs will be able to connect to OCS")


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
                f.write(f"{ocs_link['dst_node']} {ocs_link['dst_port']} ")
                f.write(f"{ocs_link['bandwidth']} {ocs_link['latency']} ")
                f.write(f"{ocs_link['loss_rate']:.3f}\n")


def main():
    """Main entry point for the topology generator."""
    parser = argparse.ArgumentParser(
        description='Generate Two-Layer ToR-OCS Network Topology',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # Generate using config file
  python gen_tor_ocs_topo.py --config tor_ocs_config.json --output tor_ocs_topo.txt
  
  # Generate with command line parameters
  python gen_tor_ocs_topo.py --num_hosts 16 --gpu_per_host 2 --output tor_ocs_topo.txt
        """
    )
    
    parser.add_argument('--config', type=str, help='Path to JSON configuration file')
    parser.add_argument('--output', type=str, required=True, help='Output topology file path')
    parser.add_argument('--num_hosts', type=int, help='Number of GPU hosts')
    parser.add_argument('--gpu_per_host', type=int, help='Number of GPUs per host')
    parser.add_argument('--gpu_type', type=str, help='GPU type (e.g., H100)')
    parser.add_argument('--num_tor_switches', type=int, help='Number of ToR switches')
    parser.add_argument('--hosts_per_tor', type=int, help='Number of hosts per ToR')
    parser.add_argument('--num_ocs', type=int, help='Number of OCS devices')
    parser.add_argument('--ocs_ports', type=int, help='Ports per OCS')
    parser.add_argument('--host_to_tor_bw', type=str, help='Host to ToR bandwidth (e.g., 100Gbps)')
    parser.add_argument('--tor_to_ocs_bw', type=str, help='ToR to OCS bandwidth (e.g., 400Gbps)')
    parser.add_argument('--latency', type=str, help='Link latency (e.g., 1000ns)')
    parser.add_argument('--loss_rate', type=float, help='Packet loss rate')
    
    args = parser.parse_args()
    
    if not args.config and not args.num_hosts:
        parser.error("Either --config or topology parameters must be provided")
    
    # Parse configuration
    config = parse_config(args.config, args)
    
    # Generate topology
    print(f"Generating two-layer ToR-OCS topology with configuration:")
    print(json.dumps(config, indent=2))
    
    generator = TorOcsTopologyGenerator(config)
    generator.generate()
    
    # Write to file
    topology_data = generator.get_topology_data()
    write_topology_file(topology_data, args.output)
    
    print(f"\nTopology successfully generated: {args.output}")
    print(f"- Total nodes: {config['num_hosts'] * config['gpu_per_host'] + config['num_tor_switches']}")
    print(f"- ToR switches: {config['num_tor_switches']}")
    print(f"- OCS devices: {config['num_ocs']}")
    print(f"- GPU-ToR links: {len(topology_data['links'])}")
    print(f"- ToR-OCS links: {len(topology_data['ocs_links'])}")


if __name__ == '__main__':
    main()

