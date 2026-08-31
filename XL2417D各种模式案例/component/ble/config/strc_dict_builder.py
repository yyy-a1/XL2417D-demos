########################################################################################
#
# @file strc_dict_buider.py
#
# @brief scons module that builds the trace dictionary
#
# Copyright (C) RivieraWaves 2009-2015
#
#########################################################################################

import sys
import os

import imp
import SCons.Util
import scutils
import re
from math import ceil

OUTSTR_DICT = '[py DICT]'

svn_path        = "#/../ip"
xls2h_path      = "#/../tools/reg_xls2h/reg_xls2h.py"
xls2h_h_path    = "#/../tools/reg_xls2h/reg_xls2h_h.py"
xls2h_xls_path  = "#/../tools/reg_xls2h/reg_xls2h_xls.py"

TRACE_PATTERN       = '/*@TRACE'
TRACE_END_PATTERN   = '*/'
TRACE_DESC_PATTERN  = '@trc_desc'
TRACE_VAR_PATTERN   = '@trc_var'
TRACE_REF_PATTERN   = '@trc_ref'
TRACE_ARR_PATTERN   = '@trc_arr'
TRACE_EXC_PATTERN   = '@trc_exec'
TRACE_UNION_PATTERN = '@trc_union'
TRACE_NO_PAD        = '@NO_PAD'
tag_list = [TRACE_DESC_PATTERN, TRACE_VAR_PATTERN, TRACE_REF_PATTERN, TRACE_ARR_PATTERN, TRACE_EXC_PATTERN, TRACE_UNION_PATTERN, TRACE_NO_PAD]

tab_spaces = 4.0

if hasattr(int, "bit_length"):
    def bit_length(num):
        return num.bit_length()
else:
    #Python version < 2.7
    import math
    def bit_length(num):
        return int(math.log(num, 2))
    
def outstr_gen(s, target, source, env):
    for t in target:
        print '%16s ' % (env['OUTSTR']) + t.name

def get_svn_string():
    """ Return info line with svn revision number
    """
    import subprocess

    if SCons.Util.WhereIs('svnversion') == None:
        return ''
    
    get_svn_ver = subprocess.Popen(["svnversion", "-c", scutils.ext_path(svn_path)], stderr=subprocess.PIPE, stdout=subprocess.PIPE)
    if get_svn_ver.stderr.read().strip('\n\t\r') == '':
        svn_ver = '# Svn Rev: ' + re.sub(r'.*:', '', get_svn_ver.stdout.read().strip('\n\t\r')).split(" ", 2)[0]
    else:
        svn_ver = '#'

    return svn_ver

def get_id_string():
    """ Return info line with logname + date + time
    """
    import datetime
    return os.environ.get('LOGNAME','-') + \
        datetime.datetime.today().strftime(' %b %d %Y %H:%M:%S')

def trace_builder_action(target, source, env):
    """This function is the entry point of this file. It defines the location of the 
    trace dictionary file, the environment variables and the command to build the
    trace dictionary"""
    
    #Every file used for env.Command needs to have a path starting with builddir 
    #(because of Alias(ext_dir, build_dir))
    
#     global trc_fw_def_path
#     global trc_fw_def_filename
    global trc_dict_dir
    global trc_dict_path
    global trc_dict_filename
    global trc_viewer_app
    
    map_expr_path   = os.path.join(env['OBJ_DIR'], 'dbg', 'src', 'dbg_trc.i')
    trc_dict_dir    = os.path.join(env['BUILD_DIR'], 'trace_dictionary')
#     map_info_path   = os.path.join(trc_dict_dir, 'trace_map_info.py')
    trc_dict_path   = os.path.join(trc_dict_dir, 'trc_dict.py')
    trc_bitmap_path = os.path.join(trc_dict_dir, 'trc_bitmap.py')
#     trc_fw_def_path = os.path.join(trc_dict_dir, 'trc_fw_def.py')
    trc_viewer_app  = os.path.join(scutils.ext_path('#/../tools'), 'wvt')
    
    if not os.path.exists(trc_viewer_app):
        raise Exception("%s not found"%(trc_viewer_app))

    #Include paths for module loading
    sys.path.append(os.path.join(trc_viewer_app, 'src'))
    sys.path.append(trc_dict_dir)

#     filename = os.path.basename(trc_fw_def_path)
#     trc_fw_def_filename = filename[:filename.index('.')]
    filename = os.path.basename(trc_dict_path)
    trc_dict_filename = filename[:filename.index('.')]
    sys.dont_write_bytecode = True
     
    source      = env['PREPROC_SRC']

    #Dependency on registers and 
    trc_regs  = [r[0] for r in env['TRC_REGS']]
    trc_regs += [env.Value(r[1]) for r in env['TRC_REGS']]

    env.Depends(trc_bitmap_path, xls2h_path)
    env.Depends(trc_bitmap_path, xls2h_h_path)
    env.Depends(trc_bitmap_path, xls2h_xls_path)
    
    env.Depends(trc_dict_path, map_expr_path)
    env.Depends(trc_dict_path, trc_bitmap_path)
    env.Command(trc_bitmap_path, trc_regs, trc_bitmap_build, PRINT_CMD_LINE_FUNC=outstr_gen, OUTSTR=OUTSTR_DICT)
    env.Command(trc_dict_path, source, trace_dict_build, PRINT_CMD_LINE_FUNC=outstr_gen, OUTSTR=OUTSTR_DICT)
#     env.AddPreAction(trc_dict_path, trc_dict_path)

#     #TODO[AAL] debug: remove Delete(target)
#    env.AlwaysBuild(trc_dict_path)
     
    #Prevent builder from deleting the target
    env.Precious(trc_dict_path)
    env.Precious(trc_bitmap_path)
    
def check_utils():
    """Check whether rw_types.py is in trace_dictionary/utils and creates it in case"""
    
    #Remove rw_types.py in build folder if found
    rw_types = os.path.join(trc_dict_dir, 'co', 'rw_types.py')
    if os.path.isfile(rw_types):
        import shutil
        shutil.rmtree(os.path.join(trc_dict_dir, 'co'))

    m = __import__('co.rw_types', globals(), locals(), fromlist="*") 
    try:
        attrlist = m.__all__
    except AttributeError:
        attrlist = dir(m)        
    for attr in [a for a in attrlist if '__' not in a]:
        globals()[attr] = getattr(m, attr)

def load_trc_dict():
    """Load/Reload all the definitions of the trace dictionary"""

#     if trc_dict_filename in sys.modules:
#         if sys.version_info < (2,7):
#             if os.path.isfile(trc_dict_path + 'c'):
#                 os.remove(trc_dict_path + 'c')
# 
#         del sys.modules[trc_dict_filename]
#         import_instr = "from %s import *"%(trc_dict_filename)
#         exec import_instr
#         trc_dict = __import__(trc_dict_filename, globals(), locals(), fromlist="*")
#         reload(trc_dict)
#         import_instr = "from %s import *"%(trc_dict_filename)
#         exec import_instr
#         trc_dict = __import__(trc_dict_filename, globals(), locals(), fromlist="*")
#     else:
#         #Import trace dictionary file including FW definitions
#         trc_dict = __import__(trc_dict_filename, globals(), locals(), fromlist="*")
    
    if sys.version_info < (2,7):
        if os.path.isfile(trc_dict_path + 'c'):
            os.remove(trc_dict_path + 'c')
            
    f, filename, description = imp.find_module(trc_dict_filename)
    trc_dict = imp.load_module(trc_dict_filename, f, filename, description)
    
    try:
        attrlist = trc_dict.__all__
    except AttributeError:
        attrlist = dir(trc_dict)        
    for attr in [a for a in attrlist if '__' not in a]:
        globals()[attr] = getattr(trc_dict, attr)

def string2num(symbol):
    """Convert a hexadecimal or integer number represented in a string format to a python
    integer"""
    
    if symbol[:2] == "0x":
        #Hexadecimal
        val = int(symbol, 16)
    else:
        #Integer
        val = int(symbol)
    return val

typedef_general_pattern     = re.compile("^typedef[ ]*(.+?) [(]*([*]*\w+)[ )]*(?:\(.+?\))?;")
struct_field_pattern        = re.compile("^([^\/^}]+?)[ ]*([*]+?)?[ (]*(\w+)[)]*(\[[(]*(\w+)?[)]*\])?(?:\(.*\))?;")#previous ^([^\/^}]+?)[ ]*([\/*]*\w+)(?:\[(\w+)\])?;
enum_name_only_pattern      = re.compile("^(\w+)[ ]*,{0,1}") #"^([^ ^\/^=]+)[ ]*,{0,1}"
enum_value_pattern          = re.compile("^(\w+)[ ]*=[ ]*([^,\/\/]+),{0,1}") #^([^ ^\/^=]+)[ ]*=[ ]*([^\/\/]+),{0,1}

def get_elements(enum, command):
    """BUILT-IN function used to get all the values of an enum"""
    elements = []

    for name in enum.names():
        cmd_expanded = command.replace("#","'%s'"%(name))
        exec "result = " + cmd_expanded
        elements.append(result)
    
    return elements

def create_union(union_name, ref_field, data, structures):
    """BUILT-IN function used in trace and fw definitions to create a CStruct union"""
    try:
        union = "%s_union_%s_ = [\n"%(' '*int(tab_spaces), union_name)
        
        padding = ' '*(int(tab_spaces * ceil(len(union)/tab_spaces)))
        
        if type(data) == list:
            for count in range(len(data)):
                data_name = data[count]
                el = globals().get(data_name[1:], None)
                if isinstance(el, CEnum):
                    union += create_union_from_CEnum(padding, 
                                                     ref_field, 
                                                     data_name, 
                                                     el, 
                                                     structures)
        elif isinstance(data, CEnum):
            data_name = "@" + globals().keys()[globals().values().index(data)]
            union += create_union_from_CEnum(padding, 
                                             ref_field, 
                                             data_name, 
                                             data, 
                                             structures)
        else:
            raise Exception("create_union type %s not supported"%(type(data)))
        union += padding + ']\n\n'
    except Exception:
        _, err, _ = sys.exc_info()
        print "Error creation union %s:\n%s"%(union_name, err.message)

    return union

def create_union_from_CEnum(padding, ref_field, data_name, data, structures):
    """Creates entries of a CStruct union given an enum, reference field and structures"""

    union = ""
    count = 0
    
    if type(structures) == list:
        structures = dict(structures)
        
    for enum_entry_name in data.names():
        value = enum_entry_name
        #TODO[AAL] use directly the union and get the name using union.__name__
        if type(structures) == str:
            cmd_expanded = structures.replace("#", "'%s'"%(value))
            exec "value= " + cmd_expanded
        elif type(structures) == dict:
            if value in structures:
                value = structures[value]
        
        exist = value in globals()
        if exist:
            union += "%s([(\"%s\", %s)], \"%s == %s.%s\"),\n"%(padding, 
                                                               enum_entry_name,
                                                               value, 
                                                               ref_field, 
                                                               data_name, 
                                                               enum_entry_name)
            count += 1
        else:
            #Enable to print all the missing structures
#             print "enum_entry_name: ", enum_entry_name
            pass
    return union

def read_inline_tag(tag, lines, field_name, type = None):
    ret = ""
    definition = ""
    internal_tag_def = []

    if tag == TRACE_DESC_PATTERN:
        fields = {}
        field_names = []
        bits = []
        line_cnt = 0
        while line_cnt < len(lines):
            line = lines[line_cnt]
            if line.find('*/') != -1:
                line_cnt += 1
                break
            line = line.replace('*','').strip()
            subfields = line.strip().split('|')
            if subfields[0].rstrip() == 'bit':
                bits += subfields[1:]
            elif subfields[0].rstrip() == 'def':
                subfields = subfields[1:]
                for field_cnt in range(len(subfields)):
                    #Get field name
                    name = subfields[field_cnt].strip()
                    
                    #Compute lsb
                    bit_range = bits[field_cnt].strip().split('..')
                    if bit_range[0] != '':
                        if len(bit_range) == 2:
                            #length > 1
                            lsb = int(bit_range[1])
                            mask = (1 << (int(bit_range[0]) - lsb + 1)) - 1
                            mask <<= lsb
                        else:
                            #single bit
                            lsb = int(bit_range[0])
                            mask = 1 << lsb
    
                        #Update fields definition
                        fields[name] = [hex(lsb), hex(mask), 'None', 'None']
                        field_names.append(name)
            elif line != "":
                words = line.split(' ')
                if words[0] in tag_list:
                    field = words[1][:-1]
                    tag_def, tag_num_lines = read_inline_tag(words[0], lines[line_cnt+1:], field)
                    line_cnt += tag_num_lines - 1
                    internal_tag_def.append(tag_def)
                    fields[field][2] = "%s_enum"%(field)
                else:
                    if words[0][:-1] in fields:
                        if words[1] == "only" and words[2] == "if":
                            if words[3] in fields:
                                bit_range = words[5].strip().split('..')
                                if len(bit_range) == 2:
                                    cond = "'$%s >= %s and $%s <= %s'"%(words[3], int(bit_range[0], 2), words[3], int(bit_range[1], 2))
                                else:
                                    cond = "'$%s == %s'"%(words[3], int(bit_range[0], 2))
                                fields[words[0][:-1]][3] = cond
                            else:
                                raise Exception("Error %s: %s not present in fields"%(field_name, words[0]))
                        else:
                            raise Exception("Error %s: %s not supported"%(field_name, words[1]))
                    else:
                        raise Exception("Error %s: %s not present in fields"%(field_name, words[0]))
            line_cnt += 1
        reg = "%s_reg = Register(%s, [\n"%(field_name, type)
        padding = ' '*(int(tab_spaces * ceil(len(reg)/tab_spaces)))
        for field_name in field_names:
            reg += padding + "('%s', %s),\n"%(field_name, ', '.join(fields[field_name]))
        reg += "%s])"%(padding)
        
        ret = "\n\n".join(internal_tag_def) + '\n\n' + reg
        return (ret, line_cnt)
    elif tag == TRACE_REF_PATTERN:
        CEnum = ""
        line_list = []
        count = 0

        for line in lines:
            count += 1
            value = line.replace('*','').strip()
            if value == '' or value[0] != '-':
                break

            value = value.replace('-', '').split(':')
            line_list.append("%s = %s"%(value[1].strip().replace(' ', '_'), int(value[0], 2)))

        if len(line_list) < 254:
            CEnum = "%s_enum = CEnum(\n"%(field_name)
            padding = ' '*(int(tab_spaces * ceil(len(CEnum)/tab_spaces)))
            CEnum += padding + ((',\n%s')%(padding)).join(line_list)
            CEnum += "\n%s)"%(padding)
        else:
            CEnum = ""
            for i in range(0, len(line_list), 254):
                count = i / 254
                proto = "%s_enum_%d = CEnum(\n"%(field_name, count)
                padding = ' '*(int(tab_spaces * ceil(len(proto)/tab_spaces)))
                CEnum +=    proto                                                                +\
                            padding                                                              +\
                            ((',\n%s')%(padding)).join(line_list[i: min(i+254, len(line_list))]) +\
                            "\n%s)\n\n"%(padding)
            
            CEnum += "%s_enum = CEnum("%(field_name)
            for i in range(count+1):
                if i == 0:
                    CEnum += "%s_enum_%d"%(field_name, i)
                else:
                    CEnum += ", %s_enum_%d"%(field_name, i)
            CEnum += ")\n\n"
        return (CEnum, count)
            
def read_struct(name, lines, tags):
    """Converts a C struct in CStruct"""
    pad = ''
    
    #Get paddings
    if tags[TRACE_NO_PAD]:
        pad = '_no_pad_ = True\n    '

    CStruct = """class %s(CStruct):
    %s_fields_ = [\n"""%(name, pad)
    
    padding = ' '*(16)
    previous_field = None
    related_enum = None
    prep = None
    tag_field_type = None
    line_cnt = 0
    
    while line_cnt < len(lines): 
        line = lines[line_cnt].lstrip()
            
        if line[:2] == "//":
            tag_entry = line[2:].strip().split(' ', 1)
            
            if tag_entry[0] == TRACE_REF_PATTERN:
                #Check whether tag @trc_ref
                related_enum = tag_entry[1]

        elif line[:2] == "/*":
            tag_entry = line[2:].strip().split(' ', 1)
            if tag_entry[0] in tag_list:
                text = '\n'.join(lines[line_cnt:])
                end_comment = text.find('*/') + len('*/' + os.linesep)
                field_line_pos = text.find('\n', end_comment)
                field_line = text[end_comment: field_line_pos + 1]
                field = struct_field_pattern.match(field_line)
                if field:
                    type = field.group(1).split()
                    if type[0] in ["struct", "union"]:
                        type[0] = type[1]

                    if(field.group(2) == "*"):
                        type[0] = "void"
                    field_name = field.group(3)

                    tag_def, tag_num_lines = read_inline_tag(tag_entry[0], lines[line_cnt + 1:], field_name, type[0])
                    line_cnt += tag_num_lines
                    CStruct = tag_def + "\n\n" + CStruct
                    if tag_entry[0] == TRACE_DESC_PATTERN:
                        tag_field_type = "%s_reg"%(field_name)
                    elif tag_entry[0] == TRACE_REF_PATTERN:
                        tag_field_type = "%s_enum"%(field_name)
        else:
            field = struct_field_pattern.match(line)
            if field:
                #Get type
                type = field.group(1).rstrip().split()
                if type[0] in ["struct", "union"]:
                    type[0] = type[1]
                elif type[0] == "enum":
                    related_enum = type[1]

                if tag_field_type != None:
                    type[0] = tag_field_type
                    tag_field_type = None

                #Get field name
                if(field.group(2) == "*"):
                    type[0] = "void"

                field_name = field.group(3)
                if related_enum != None:
                    load_trc_dict()
                    enum_instance = globals().get(related_enum, None)
                    #related enum existing
                    prep = "'@%s.name(int($%s))', '@%s'"%(related_enum, field.group(3), related_enum)

                    #Enum field in struct
                    if type[0] == "enum":
                        last_name = enum_instance.names()[-1]
                        last_value = enum_instance.val(last_name)
                        num_bytes = ceil(bit_length(last_value)/8.0)
                        if num_bytes == uint8_t._size_:
                            type[0] = 'uint8_t'
                        elif num_bytes == uint16_t._size_:
                            type[0] = 'uint16_t'
                        elif num_bytes == uint32_t._size_:
                            type[0] = 'uint32_t'
                        else:
                            raise Exception("value %l too big", last_value)
                    related_enum = None

                if field.group(4) != None:
                    if field.group(5) == None:
                        #Array with dynamic size
                        length = '$%s'%(previous_field)
                        #Check for @trc_arr
                        for trc_arr in tags[TRACE_ARR_PATTERN]:
                            trc_arr_fields = trc_arr.split(' ', 1)
                            if trc_arr_fields[0] == field_name:
                                length = trc_arr_fields[1]
    
                        #Array with dynamic size
                        CStruct+="%s('%s', CArray(%s, '%s')"%(padding, field_name, type[0], length)
                    else:
                        #Array with fixed size
                        CStruct+="%s('%s', CArray(%s, '%s')"%(padding, field_name, type[0], field.group(5))
                else:
                    #Not array
                    CStruct+="%s('%s', %s"%(padding, field_name, type[0])
                
                if prep != None:
                    CStruct+=", %s),\n"%(prep)
                    prep = None
                else:
                    CStruct+="),\n"
                
                previous_field = field_name
        line_cnt += 1

    CStruct += "%s]"%(padding)
    return CStruct

def read_union(name, lines, tags):
    """Convert a C union in CStruct"""
    
    CStruct = """class %s(CStruct):
    _fields_ = [\n"""%(name)

    references = {}

    #Write dictionary references
    for ref in tags[TRACE_REF_PATTERN]:
        ref = ref.strip()
        if ref != "":
            if ref in tags[TRACE_VAR_PATTERN]:
                ref = tags[TRACE_VAR_PATTERN][ref]
                references.update(references.fromkeys(ref, ref))
            if type(ref) == list:
                for el in ref:
                    if el in globals():
                        references.update(references.fromkeys(globals()[el].names(), el))
            else:
                if ref in globals():
                    references.update(references.fromkeys(globals()[ref].names(), ref))

    #Search @trc_union tag
    union_cond = None
    union_prototype = True
    for line in lines: 
        line = line.strip()

        if line[:2] == "//":
            tag_entry = line[2:].split(' ', 1)
            if tag_entry[0] == TRACE_UNION_PATTERN:
                #@trc_union tag detected
                union_cond = tag_entry[1].lstrip().split()
                read_name = True
                for idx in range(len(union_cond)):
                    el = union_cond[idx]
                    if not el in ['==', '!=', '>', '<', '<=', '>=', 'and', 'or', 'not', 'in']:
                        if read_name:
                            if el[0] != '@':
                                union_cond[idx] = "$" + el
                            read_name = False
                        else:
                            if el in references:
                                union_cond[idx]  = "@%s.%s"%(references[el], el)
                            else:
                                raise Exception("union %s: Impossible to find an enumeration including %s among the following enums: %s"%(name, el, ', '.join(tags[TRACE_REF_PATTERN])))
                            read_name = True
        else:
            #Read union field
            field = struct_field_pattern.match(line)
            #Check whether union field or comment
            if field:
                instance_type = field.group(1)
                instance_name = field.group(3)
                if instance_type[:6] == "struct" or instance_type[:5] == "union" or instance_type[:4] == "enum":
                    instance_type = instance_type.split()[1]
                
                if union_prototype:
                    #_fields_ has to be created
                    union_prototype = False
                    union = "%s_union_%s_ = [\n"%(' '*int(tab_spaces), name)
                    padding = ' '*(int(tab_spaces * ceil(len(union)/tab_spaces)))
                    if union_cond == None:
                        #Case 1: first field is not marked with @trc_union because it is not related to any enum but it is used for unpacking the other fields
                        #Only uint* is supported at the moment as first field that is used in order to understand the remaining fields
                        CStruct += "%s('%s', 'union', ('%s', %s, '@%s.name(int($%s))')),\n%s]\n\n%s"%(' '*int(tab_spaces*2), name, instance_name, instance_type, references.values()[0], instance_name,' '*int(tab_spaces*2), union)
                        continue
                    else:
                        #Case 2: field marked with @trc_union which contains the condition
                        CStruct += "%s('%s', 'union'),\n%s]\n\n%s"%(' '*int(tab_spaces*2), name, ' '*int(tab_spaces*2), union)
                
                #Add entry in union
                CStruct += "%s([(\"%s\", %s)], \"%s\"),\n"%(padding, 
                                                              instance_name,
                                                              instance_type, 
                                                              ' '.join(union_cond))

    CStruct += "%s]\n\n"%(padding)
    return CStruct

def read_enum(name, lines, enum_dict):
    """Converts a C enum in python CEnum"""
    count = 0
    
    num_line_blocks = 1
    line_list = []
        
    for line in lines: 
        line = line.lstrip()
        enum_value = enum_value_pattern.match(line)
        enum_name = enum_name_only_pattern.match(line)
        if enum_value:
            val = enum_value.group(2)
            is_expression = False
            try:
                count = string2num(val)
            except ValueError:
                is_expression = True
                 
            if is_expression:
                #Expression
                expression = val
                val = val.replace('(', '')
                val = val.replace(')', ' ')
                for symbol in val.split(' '):
                    if symbol in enum_dict:
                        expression = expression.replace(symbol, str(enum_dict[symbol]))
                #TODO[AAL] try without evaluating and casting the expression to int
                val  = "exp_val = int(%s)"%(expression)
                exec val
                count = exp_val
                 
            enum_dict[enum_value.group(1)] = count
            line_list.append("%s = %s"%(enum_value.group(1), hex(count)))
            count += 1
        elif enum_name:
            enum_dict[enum_name.group(1)] = count
            line_list.append("%s = %s"%(enum_name.group(1), hex(count)))
            count += 1
    
    if len(line_list) < 254:
        CEnum = "%s = CEnum(\n"%(name)
        padding = ' '*(int(tab_spaces * ceil(len(CEnum)/tab_spaces)))
        CEnum += padding + ((',\n%s')%(padding)).join(line_list)
        CEnum += "\n%s)"%(padding)
    else:
        CEnum = ""
        for i in range(0, len(line_list), 254):
            count = i / 254
            proto = "%s_%d = CEnum(\n"%(name, count)
            padding = ' '*(int(tab_spaces * ceil(len(proto)/tab_spaces)))
            CEnum +=    proto                                                                +\
                        padding                                                              +\
                        ((',\n%s')%(padding)).join(line_list[i: min(i+254, len(line_list))]) +\
                        "\n%s)\n\n"%(padding)
        
        CEnum += "%s = CEnum("%(name)
        for i in range(count+1):
            if i == 0:
                CEnum += "%s_%d"%(name, i)
            else:
                CEnum += ", %s_%d"%(name, i)
        CEnum += ")\n\n"
    return CEnum

def export_data(data, tags, exceptions, exported_data, enum_dict, trc_dict_file):
    """Convert in python one fw definition and exports it in the trace dictionary"""

    lines = data.split(os.linesep)
    
    #get type and name
    definition = lines[0].split(" ")
    
    try:
        #Ignore if commented block
        if definition[0][:2] in ["//", "/*"]:
            return

        #Replace in case of typedef
        if definition[0] == "typedef":
            if definition[1] == "struct":
                last_line = lines[-1].lstrip()
                definition[1] = last_line[2:last_line.index(";")]
                definition[0] = "struct"
            else:
                match = typedef_general_pattern.match(lines[0].lstrip())
                if match:
                    definition[0] = "type"
                    definition[1] = match.group(2)
                    definition[2] = match.group(1)
                    if definition[1][0] == "*":
                        definition[1] = definition[1].replace('*','')
                        definition[2] = "void"
                else:
                    raise Exception("Typedef not recognized %s"%(lines[0]))
        
        lines = lines[1:]
        try:
            if definition[1] in exported_data[definition[0]]:
                return
        except Exception:
            _, err, _ = sys.exc_info()
            print err.message
            
        if definition[0] == "enum":
            #Enum
            #return dictionary with all enum definitions in the current file
            data = read_enum(definition[1], lines, enum_dict)
        elif definition[0] == "struct":
            #struct
            data = read_struct(definition[1], lines, tags)
        elif definition[0] == "union":
            #union
            load_trc_dict()
            data = read_union(definition[1], lines, tags)
        else:
            #type
            #TODO[AAL] maybe it could be simplified to a python alias new_type = type (e.g. llc_proc_error_cb = void)
            data = "%s = %s"%(definition[1], definition[2])
        
        #Get trace execution tag
        if len(tags[TRACE_EXC_PATTERN]) > 0:
            padding = ' ' * int(tab_spaces)
            data += "\n\n%sdef unpack(self, buf, parent = None, fields = None, cursor = 0):\n"%(padding)
            
            #Call superclass function
            data += '%ssuper(self.__class__, self).unpack(buf, parent, fields, cursor)'%(padding*2)
    
            tags[TRACE_EXC_PATTERN] = [x.replace('$', 'self.') for x in tags[TRACE_EXC_PATTERN]]
            data += '\n' + padding*2 + ('\n' + padding*2).join(tags[TRACE_EXC_PATTERN])
            
            #Return buf
            data += '\n' + padding *2 + 'return buf'
    
        if exceptions != "":
            exceptions =  "\ntry:\n%s%s\nexcept:\n%spass"%(' '*int(tab_spaces), exceptions, ' '*int(tab_spaces))
            data += exceptions + "\n\n"
        else:
            data += "\n\n"
    
        trc_dict_file.write(data)
        exported_data[definition[0]].append(definition[1])
    except Exception:
        print "Error with following construct:\ntype:%s\nname:%s%s"%\
              (definition[0], definition[1], "\n" + definition[2] if len(definition)==3 else "")
        raise

def export_fw_defs(source, trc_dict_file):
    """Export all the firmware definitions tagged with /*@TRACE*/
    converting them in python(CStruct, CEnum or alias)"""
    
    exported_data = {'enum': [], 'struct': [], 'union': [],'type': []}
    exported_lines = []
    enum_dict = {}
    
#     print "Export FW definitions in file: %s"%(trc_dict_path)
    
    #---------------------------------
    #Solution 1: Use trace pattern + scons File class
    #---------------------------------

    #Search for TRACE_PATTERN in each preprocessed source file
    for node in source:
        preproc_file = node.get_contents()
        pos = preproc_file.find(TRACE_PATTERN)

        #Search TRACE_PATTERN
        while pos != -1:
            start = pos + len(TRACE_PATTERN) 
            
            #Check tags and exceptions
            trc_hdr_end = preproc_file.index(TRACE_END_PATTERN, start)
            def_start = trc_hdr_end + len(TRACE_END_PATTERN) + len(os.linesep)
            
            #Check if already exported
            definition = preproc_file[def_start:preproc_file.index(os.linesep, def_start)]
            
            if definition[:14] != "typedef struct":
                if definition in exported_lines:
                    pos = preproc_file.find(TRACE_PATTERN, def_start)
                    continue
                else:
                    exported_lines.append(definition)

            exceptions = ""
            tags = {TRACE_VAR_PATTERN: {}, TRACE_DESC_PATTERN: [], TRACE_REF_PATTERN: [], TRACE_ARR_PATTERN: [], TRACE_EXC_PATTERN: [], TRACE_NO_PAD: False}
            if trc_hdr_end - start != 0:
                trc_hdr = preproc_file[start + len(os.linesep): trc_hdr_end].replace('* ','').strip(' ')
                cursor = 0
                
                #Load dictionary in case of references
                if TRACE_REF_PATTERN in trc_hdr:
                    load_trc_dict()

                #Get trace header lines
                trc_hdr_lines = trc_hdr.split(os.linesep)
                for trc_hdr_line in trc_hdr_lines:
                    trc_hdr_line = trc_hdr_line.strip()
                    #Check whether line starts with a tag
                    first_word = trc_hdr_line.split(' ', 1)[0]
                    if first_word in tag_list:
                        if first_word == TRACE_VAR_PATTERN:
                            trc_var = trc_hdr_line[len(TRACE_VAR_PATTERN):].lstrip()
                            #Execute variable and save in dictionary
                            exec trc_var
                            var_name = trc_var.split(' ', 1)[0]
                            tags[TRACE_VAR_PATTERN][var_name] = locals()[var_name]
                        elif first_word == TRACE_NO_PAD:
                            tags[TRACE_NO_PAD] = True
                        else:
                            #Store tag parameters
                            tags[first_word] += trc_hdr_line[len(first_word):].lstrip().split(',')
                    else:
                        if trc_hdr_line.strip() != "":
                            #Exceptions present
                            exceptions += trc_hdr_line + '\n%s'%(' '*int(tab_spaces))
            pos   = def_start
            start = pos

            #Check whether typedef
            if preproc_file[start: start + 7] == "typedef":
                if preproc_file[start + 8: start + 14] == "struct":
                    #Typedef struct
                    pos = preproc_file.index('}', pos)
                stop = preproc_file.index(';', pos)
            else:
                stop = preproc_file.index('}', pos)
            data = preproc_file[start : stop + 1]

            #Export data in trace_dictionary and map_info
            export_data(data, tags, exceptions, exported_data, enum_dict, trc_dict_file)
                
            pos = preproc_file.find(TRACE_PATTERN, stop)
    return exported_data

def export_trace_definition(trace_def, exported_enums, trc_dict_file):
    """Create one trace definition and binds it with the fw definitions. Traces are read from the file
    dbg_trc.i and are marked with the tag @TRACE_DEF"""

    linesep = os.linesep
    padding = ' '*16
    unions = ""
    pad = ""

    text = trace_def.replace("*", "")
    trace_name_tag      = "TRC_NAME:"
    trace_var_tag       = "TRC_VARS:"
    trace_unions_tag    = "TRC_UNION:"
    trace_pad_tag       = "@NO_PAD"

    #Solution: Use index. time over 100000 iterations: 1.62199997902
    #Get trace name 
    name_idx = text.index(trace_name_tag)
    name_start = name_idx + len(trace_name_tag)
    name_stop = text.find(linesep, name_start)
    if name_stop == -1:
        linesep = '\n'
        name_stop = text.find(linesep, name_start)
    name = text[name_start: name_stop].strip()
    field_begin = name_stop
    
    #Get vars
    vars_idx = text.find(trace_var_tag, name_stop)
    vars_stop = name_stop
    if vars_idx != -1:
        vars_start = vars_idx + len(trace_var_tag)
        vars_stop = text.index(linesep, vars_start)
        vars = text[vars_start: vars_stop].strip().split(';')
        
        for var in vars:
            var = var.strip()
            try:
                exec var
            except:
                raise Exception("name: %s - %s cannot be executed"%(name, var))

    #Unions
    unions_idx = text.find(trace_unions_tag, vars_stop)
    unions_stop = name_stop
    if unions_idx != -1:
        unions_start = unions_idx + len(trace_unions_tag)
        unions_stop = text.index(')' + linesep, unions_start) + 1 + len(linesep) 
        unions_raw = text[unions_start: unions_stop].strip().split(';')
        
        for union in unions_raw:
            cmd = "unions += create_union%s"%(union)
            exec cmd

        
    #Get paddings
    pad_idx = text.find(trace_pad_tag, name_stop)
    pad_stop = name_stop
    if pad_idx != -1:
        pad = '_no_pad_ = True\n    '
        pad_stop = pad_idx + len(trace_pad_tag)

    field_begin = max(pad_stop, vars_stop, unions_stop)

    #Get fields
    fields = "\n"
    field_text = text[field_begin:].strip().split(linesep)
    for field in field_text :
        field = field.strip()
        if field != "":
            subfields = field.rsplit(')', 1)[0].rsplit(',', 1)
            last_subfield = subfields[1].strip()
            if last_subfield in locals():
                field = '%s, \n%s%s),'%(subfields[0], padding, locals()[last_subfield])
            fields += padding + field + "\n"

    trace = """class %s(CStruct):
    %s_fields_ = [%s%s]\n\n%s\n\n"""%(name, pad, fields, padding, unions)
    
    trc_dict_file.write(trace)
    
def create_map_info(map_info_path, source, map_expr_file):
    pass

def create_trc_dict(source, map_expr_file):
    check_utils()
    
    trc_dict_file = open(trc_dict_path, 'w', 0)
    
    #Write IP version
    trc_dict_file.write("# Generated for FW:\n%s %s\n\n"%(get_svn_string(), get_id_string()))
    
    #Write header
    trc_dict_file.write(trc_dict_header)
    
    #Import rw_types module
    exported_data = export_fw_defs(source, trc_dict_file)

    #TODO[AAL]
    #It's possible to simply copy the trace definitions or move mapping expressions in a different file.
    #The trace viewer application can perform the conversion from mapping expressions to CStruct once opened
    
    #----------------------------------
    #Part 2: Write mapping expressions
    #----------------------------------
    #Import firmware definitions 
    load_trc_dict()
    
#     print "Export trace definitions"
    trc_dict_file.write(trace_def_header)

    expr_file = map_expr_file.get_contents()
    
    TRACE_DEF_PATTERN = "/*  @TRACE_DEF"
    pos = expr_file.find(TRACE_DEF_PATTERN)
    #Search TRACE_DEF_PATTERN
    while pos != -1:
        start = pos + len(TRACE_DEF_PATTERN) + len(os.linesep)
        stop  = expr_file.find("*/", start)
        trace_def       = expr_file[start : stop + 1]
        
        #Export trace definition
        export_trace_definition(trace_def, exported_data["enum"], trc_dict_file)
        
        pos = expr_file.find(TRACE_DEF_PATTERN, stop)

    #Import firmware definitions 
    load_trc_dict()
    
    #Export top level trace
    export_trace_definition(top_level_trace, exported_data["enum"], trc_dict_file)
    
    trc_dict_file.close()
#     print "Created trace dictionary file"

#     destination_path = os.path.join(trc_viewer_app, 'src', 'co')
# 
# #     print "Copy to %s"%(destination_path)
#     os.system('cp %s %s'%(trc_dict_path, destination_path))

    #---------------------------------
    #Solution 2: Use formulas from dbg_trc.h pattern + scons File class
    #---------------------------------
    #Read list of needed formulas
#     with open(map_expr_file, 'r') as map_expr_fd:
#         data = map_expr_fd.read()
#         marker, pos = trace_definition, 0
#         while data.find(marker) != -1:
#             pos = data.find(marker)
#             start = data.find('{', pos)
#             stop = data.find('}', pos)
#             data_list.append(data[start : stop+1].replace('\n', ''))
#             break
            
    #Save needed information in a list
    
#     map_info_file = open(path, 'w')

    #Check whether these information are available in any of the source files
        #If yes -> Save the filename + needed information in map_info
        #If no  -> Move to the next file
    
#     map_info_file.close()

def trc_bitmap_build(target, source, env):
#     print "trc_bitmap"
    
    #Check whether rw_types.py is present (and create it if it does not exist)
    check_utils()
    
    #Import reg_xls2h module
    sys.path.append(scutils.ext_path('#/../tools/reg_xls2h'))
    import reg_xls2h
    
    #Open target file
    trc_bitmap_file = open(target[0].rstr(), 'w', 0)
    
    #Write IP version
    trc_bitmap_file.write("# Generated for FW:\n%s %s\n\n"%(get_svn_string(), get_id_string()))
    
    #Write header
    trc_bitmap_file.write(trc_bitmap_header)
    
    #Generate registers to export
    for xlsname, sheetname, regaccess in env['TRC_REGS']:
        regs = reg_xls2h.reg_xls2h(xlsname, sheetname, regaccess, "", verbose=False)
        regs.read_xls()
        bitMap = regs.gen_bitMap(sheetname)
        trc_bitmap_file.write(bitMap + "\n\n")
    
    #Close file
    trc_bitmap_file.close()

#     destination_path = os.path.join(trc_viewer_app, 'src', 'co')
#     os.system('cp %s %s'%(target[0].rstr(), destination_path))

def trace_dict_build(target, source, env):
    """This function gets the target dependencies and trigger the dictionary building"""
    #Obtain information about the changed dependencies
    compile_info= target[0].get_stored_info().binfo
    compile_info.prepare_dependencies()
    
    if hasattr(compile_info, 'bdepends') and len(compile_info.bdepends) == 1:
        map_expr_file = compile_info.bdepends[0]    
    else:
        #check using target[0].get_binfo()
        compile_info= target[0].get_binfo()
        compile_info.prepare_dependencies()
        map_expr_file = compile_info.bdepends[0]

    create_trc_dict(source, map_expr_file)

def trace_map_info_build(target, source, env):
    """This function checks whether the trace_map_info file or sources have changed 
    and updates the trace_map_info and the dictionary file"""
    map_info_file = target[0]

    #Obtain information about the changed dependencies
    compile_info= target[0].get_stored_info().binfo
    compile_info.prepare_dependencies()
    
    if hasattr(compile_info, 'bdepends'):
        map_expr_file = compile_info.bdepends[0]    
    else:
        #check using target[0].get_binfo()
        compile_info= target[0].get_binfo()
        compile_info.prepare_dependencies()
        map_expr_file = compile_info.bdepends[0]

    #Map info file exists
    if os.path.isfile(map_info_file.rstr()):
        #TODO[AAL] remove following 2 lines
        create_map_info(map_info_file.rstr(), source, map_expr_file)
        return None
    
        #Check whether map_expr_file has been modified
        map_expr_filesig = compile_info.bdependsigs[0]
        if map_expr_file.changed_since_last_build(map_info_file, map_expr_filesig):
            #Create map info file
            create_map_info(map_info_file.rstr(), source, map_expr_file)
        else:
            #Check compiled sources
            #TODO[AAL] "check compiled sources"
            #import map_info
            #     old_bkids = old.bdepends + old.bimplicit
            #     old_bkidsigs = old.bdependsigs + old.bimplicitsigs
            #     osig = dict(zip(old_bkids, old_bkidsigs))
            # 
            #     for src_file, info in osig.iteritems():
            #         print str(src_file) + ' change status: ' + str(src_file.changed_since_last_build(target[0], info))
            pass
    else:
        create_map_info(map_info_file.rstr(), source, map_expr_file)
    return None

top_level_trace = """
 *  TRC_NAME: Trace
 *  TRC_UNION: ("Payload", "$Opcode", trace_types, "'trc_%s'%(#.lower())")
 *  @NO_PAD
 *
 *  ('Length', uint16_t),
 *  ('Sequence_number', uint16_t),
 *  ('Timestamp', uint32_t),
 *  ('Opcode', uint8_t, "@trace_types.name(int($Opcode)).lower()", '@trace_types'),
 *  ('Payload', "union", CArray(uint8_t, '$Length - $Sequence_number._size_ - $Timestamp._size_ - $Opcode._size_'))"""

trace_def_header = """
#####################################################################
###############################TRACE#################################
#####################################################################

"""
trc_dict_header = """#########################################################################################
# @file trc_dict.py
#
# @brief Trace definitions. This file is automatically generated during the compilation of the FW
# and includes the structures and enumerations needed to interpret trace payload
#     
# $Copyright: (C) RivieraWaves - All Rights Reserved 2009-2016 $
#
# $Rev$
#
#########################################################################################

##########################################################################################
# IMPORTS
##########################################################################################
import string
import sys
import os

from co.rw_types import *
from trc_bitmap import *

#########################################################################################
# GLOBALS
#########################################################################################

#########################################################################################
# @brief Aliases
#########################################################################################
#_Bool = Alias for bool
_Bool = uint8_t

#void = Alias for uint32_t 
void = uint32_t

#########################################################################################
# FW DEFINITIONS
#########################################################################################
"""

trc_bitmap_header = """#########################################################################################
# @file trc_bitmap.py
#
# @brief Trace Bit Map. This file is automatically generated during the compilation of the FW
# and includes the registers listed in reglist_*.txt having last field = 'trace'
#     
# $Copyright: (C) RivieraWaves - All Rights Reserved 2009-2016 $
#
# $Rev$
#
#########################################################################################

##########################################################################################
# IMPORTS
##########################################################################################
import string
import sys
import os

from co.rw_types import *

#########################################################################################
# REGISTER DEFINITIONS
#########################################################################################
"""