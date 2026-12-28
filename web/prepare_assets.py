#!/usr/bin/env python3
"""Prepares the game data for browsers.

Shrinks the textures so that the game can be downloaded in a reasonable time, translates the
shaders from desktop GLSL to the GLSL ES of WebGL 2, and lays everything out as the virtual
file system expects it. The music is kept apart: it is streamed, not loaded with the rest.
"""

import argparse
import concurrent.futures
import os
import re
import shutil

from PIL import Image, ImageFile

# An optimized JPEG is written in one go, which needs a buffer larger than the default one
ImageFile.MAXBLOCK = 16 * 1024 * 1024

IMAGE_EXTENSIONS = ('.png', '.jpg', '.jpeg', '.bmp')

SHADER_HEADER = '''#version 300 es
precision highp float;
precision highp int;
precision highp sampler2D;
'''


def translate_shader(source, is_vertex):
    """Only the differences our shaders have between both languages are handled."""
    source = re.sub(r'^\s*#version[^\n]*\n', '', source, flags=re.MULTILINE)
    # Desktop extensions for what is a part of GLSL ES 3.00, or handled by OGRE
    source = re.sub(r'^\s*#extension[^\n]*\n', '', source, flags=re.MULTILINE)
    # Between the shaders and for uniforms, GLSL ES 3.00 goes by the names
    source = re.sub(r'layout\s*\(\s*location\s*=\s*\d+\s*\)\s*(?=uniform\b)', '', source)
    direction = 'out' if is_vertex else 'in'
    source = re.sub(r'layout\s*\(\s*location\s*=\s*\d+\s*\)\s*(?=' + direction + r'\b)', '', source)
    return SHADER_HEADER + source


def translate_material(source):
    return re.sub(r'^(\s*(?:vertex|fragment)_program\s+\S+\s+)glsl\b', r'\1glsles', source,
                  flags=re.MULTILINE)


def convert_image(source, destination, max_size):
    """The file keeps its name whatever its new format: OGRE looks at the content."""
    image = Image.open(source)
    image.load()
    if image.mode == 'P':
        image = image.convert('RGBA' if 'transparency' in image.info else 'RGB')

    is_resized = max(image.size) > max_size
    if is_resized:
        scale = max_size / max(image.size)
        size = tuple(max(1, round(length * scale)) for length in image.size)
        image = image.resize(size, Image.LANCZOS)

    if image.mode in ('RGBA', 'LA') and image.getchannel('A').getextrema() == (255, 255):
        image = image.convert('RGB' if image.mode == 'RGBA' else 'L')

    if image.mode == 'RGB':
        # Without subsampling, which would spoil the normal maps
        image.save(destination, 'JPEG', quality=88, subsampling=0, optimize=True)
    else:
        image.save(destination, 'PNG', optimize=True)

    if not is_resized and os.path.getsize(destination) > os.path.getsize(source):
        shutil.copyfile(source, destination)


def list_files(folder):
    for path, _, names in os.walk(folder):
        for name in sorted(names):
            yield os.path.relpath(os.path.join(path, name), folder)


def make_parent(path):
    os.makedirs(os.path.dirname(path), exist_ok=True)


def write_text(path, content):
    make_parent(path)
    with open(path, 'w', encoding='utf-8', newline='') as stream:
        stream.write(content)


def read_text(path):
    with open(path, encoding='utf-8', errors='surrogateescape', newline='') as stream:
        return stream.read()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', required=True, help='root of the OpenDungeons Plus sources')
    parser.add_argument('--ogre-media', required=True, help='Media folder of OGRE')
    parser.add_argument('--data', required=True, help='where to put what goes in the virtual file system')
    parser.add_argument('--music', required=True, help='where to put the music')
    parser.add_argument('--max-texture-size', type=int, default=512)
    arguments = parser.parse_args()

    for folder in (arguments.data, arguments.music):
        # Files removed from the sources must not stay
        shutil.rmtree(folder, ignore_errors=True)
        os.makedirs(folder)

    def source(*names):
        return os.path.join(arguments.source, *names)

    def data(*names):
        return os.path.join(arguments.data, *names)

    for folder in ('gui', 'models', 'particles', 'sounds'):
        shutil.copytree(source(folder), data(folder), ignore=shutil.ignore_patterns('*.md', '*.txt'))

    for name in list_files(source('particles')):
        if name.endswith('.material'):
            write_text(data('particles', name), translate_material(read_text(source('particles', name))))

    for name in list_files(source('shaders')):
        content = read_text(source('shaders', name))
        # The others are only included
        if name.endswith(('.vert', '.frag')):
            content = translate_shader(content, name.endswith('.vert'))
        write_text(data('shaders', name), content)

    with concurrent.futures.ProcessPoolExecutor() as executor:
        conversions = []
        for name in list_files(source('materials')):
            origin = source('materials', name)
            destination = data('materials', name)
            if name.lower().endswith(IMAGE_EXTENSIONS):
                make_parent(destination)
                conversions.append(executor.submit(convert_image, origin, destination,
                                                   arguments.max_texture_size))
            elif name.endswith(('.material', '.program', '.compositor')):
                write_text(destination, translate_material(read_text(origin)))

        for conversion in conversions:
            conversion.result()

    os.makedirs(data('music'))
    for name in list_files(source('music')):
        if name.endswith('.ogg'):
            # The game lists the folder to know the tracks. The page plays the actual files.
            write_text(data('music', os.path.basename(name)), '')
            shutil.copyfile(source('music', name), os.path.join(arguments.music, os.path.basename(name)))

    for folder in ('Main', 'RTShaderLib'):
        # Even the files for other shading languages are needed, as OGRE resolves every include
        shutil.copytree(os.path.join(arguments.ogre_media, folder), data('ogre', folder))

    shutil.copyfile(source('web', 'resources.cfg.in'), data('resources.cfg'))


if __name__ == '__main__':
    main()
