"""SWD helper tests use doubles only; never access USB or hardware."""
import importlib.util
import contextlib
import io
import tempfile
from pathlib import Path
import struct
import subprocess
import unittest
from unittest.mock import patch

ROOT=Path(__file__).resolve().parents[2]
SPEC=importlib.util.spec_from_file_location('p3_bench',ROOT/'tools/p3_bench.py')
p3=importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(p3)

def snapshot(**changes):
    fields=dict.fromkeys(p3.FIELDS,0)
    fields.update(magic=0x50334431,version=1,state=1,clock_hz=8000000)
    fields.update(changes)
    return struct.pack('<22I',*(fields[name] for name in p3.FIELDS))

class P3BenchTests(unittest.TestCase):
    def test_read_state_and_address_bits(self):
        box=p3.parse_mailbox(snapshot(present_lo=1,present_hi=0x80000000))
        self.assertEqual(box['addresses'],[0,63])
        self.assertEqual(box['state_name'],'WAITING')

    def test_wrong_image_cannot_authorize_a_write(self):
        for data in (b'',snapshot(magic=0),snapshot(version=2),snapshot(state=99),snapshot(result=99)):
            with self.subTest(data=data),self.assertRaises(ValueError): p3.parse_mailbox(data)

    def test_assign_requires_one_physical_driver(self):
        box=p3.parse_mailbox(snapshot())
        with self.assertRaises(ValueError): p3.validate_action(box,'assign0',False)
        self.assertEqual(p3.validate_action(box,'assign0',True),0xc0de0002)
        self.assertEqual(p3.validate_action(box,'assign1',True),0xc0de0003)

    def test_no_queued_command_busy_boot_or_bad_clock(self):
        for values in ({'state':0},{'state':2},{'state':5},{'command':1},{'clock_hz':0}):
            with self.subTest(values=values),self.assertRaises(ValueError):
                p3.validate_action(p3.parse_mailbox(snapshot(**values)),'scan',False)

    def test_scan_and_verify_do_not_need_assign_flag(self):
        box=p3.parse_mailbox(snapshot())
        for action,number in [('scan',1),('verify0',4),('verify1',5)]:
            self.assertEqual(p3.validate_action(box,action,False),0xc0de0000|number)

    @patch.object(p3.subprocess,'run')
    def test_cli_hotplug_and_serial_no_flash_operation(self,run):
        run.return_value=subprocess.CompletedProcess([],0,'ok','')
        p3.cli('programmer','123','-u','0x20000000','88','snapshot.bin')
        args=run.call_args.args[0]
        self.assertIn('mode=HOTPLUG',args)
        self.assertIn('sn=123',args)
        self.assertNotIn('-w',args)
        self.assertNotIn('-rdu',args)
        self.assertNotIn('-rst',args)

    @patch.object(p3.subprocess,'run')
    def test_cli_nonzero_exit_preserved(self,run):
        run.return_value=subprocess.CompletedProcess([],1,'No target','error')
        with self.assertRaisesRegex(RuntimeError,'No target'):
            p3.cli('programmer',None,'-u','0x20000000','88','snapshot.bin')

    @patch.object(p3,'cli')
    def test_missing_snapshot_is_error(self,cli):
        cli.return_value='Error: no ST-Link'
        with self.assertRaisesRegex(RuntimeError,'no ST-Link'):
            p3.read_status('programmer',None)

    @patch.object(p3,'cli')
    def test_read_snapshot_uses_ram_upload(self,cli):
        def upload(_programmer,_serial,*args):
            self.assertEqual(args[:3],('-u','0x20000000','88'))
            Path(args[3]).write_bytes(snapshot(state=3,result=1))
            return 'read ok'
        cli.side_effect=upload
        box,log=p3.read_status('programmer',None)
        self.assertEqual(box['result_name'],'OK')
        self.assertEqual(log,'read ok')


    def invoke_action(self, statuses, **changes):
        with tempfile.TemporaryDirectory() as directory:
            with patch.object(p3,'ROOT',Path(directory)), \
                 patch.object(p3,'find_programmer',return_value='programmer'), \
                 patch.object(p3,'read_status',side_effect=statuses) as read, \
                 patch.object(p3,'cli',return_value='write ok') as cli, \
                 patch.object(p3.time,'sleep'), \
                 patch('sys.argv',['p3_bench.py','--action','assign0','--one-driver']), \
                 contextlib.redirect_stdout(io.StringIO()):
                if changes.get('error'):
                    with self.assertRaises(RuntimeError): p3.main()
                else: p3.main()
                self.assertEqual(cli.call_count,1)
                self.assertEqual(cli.call_args.args,('programmer',None,'-w32','0x20000008','0xc0de0002'))
                return read.call_count

    def test_request_acknowledged_by_new_run_id(self):
        old=p3.parse_mailbox(snapshot(run_id=7))
        new=p3.parse_mailbox(snapshot(state=2,run_id=8))
        self.assertEqual(self.invoke_action([(old,''),(new,'')]),2)

    def test_no_ack_does_not_replay_assignment(self):
        old=p3.parse_mailbox(snapshot(run_id=7))
        self.assertEqual(self.invoke_action([(old,'')]*6,error=True),6)

    def test_reset_counter_does_not_replay_assignment(self):
        old=p3.parse_mailbox(snapshot(run_id=7))
        reset=p3.parse_mailbox(snapshot(run_id=0))
        self.assertEqual(self.invoke_action([(old,''),(reset,'')],error=True),2)

if __name__=='__main__': unittest.main()
