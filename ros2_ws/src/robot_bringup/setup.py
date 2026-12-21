import os
from glob import glob
from setuptools import find_packages, setup

package_name = 'robot_bringup'

setup(
    name=package_name,
    version='1.0.0',
    packages=find_packages(exclude=['test']),
    data_files=[
        ('share/ament_index/resource_index/packages', ['resource/' + package_name]),
        ('share/' + package_name, ['package.xml']),
        (os.path.join('share', package_name, 'launch'), glob('launch/*.launch.py')),
        (os.path.join('share', package_name, 'config'), glob('config/*.yaml')),
    ],
    install_requires=['setuptools', 'pyserial'],
    zip_safe=True,
    maintainer='Developer',
    maintainer_email='dev@robot.local',
    description='Hardware bringup for Raspberry Pi 4, RPLidar, and STM32',
    license='Apache-2.0',
    entry_points={
        'console_scripts': [
            'stm32_serial_node = robot_bringup.stm32_serial_node:main',
        ],
    },
)