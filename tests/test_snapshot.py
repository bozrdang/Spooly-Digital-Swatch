"""Run with Python 3 and Jinja2; the same template is loaded by Home Assistant.
Tests use a reduced, anonymized fixture of the supplied Home Assistant state dump.
"""
import json
from dataclasses import dataclass
from pathlib import Path
from jinja2.sandbox import ImmutableSandboxedEnvironment
import unittest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'home-assistant/snapshot.jinja'

@dataclass
class State:
    state: str
    attributes: dict

class States(dict):
    def __call__(self, eid):
        return self[eid].state if eid in self else 'unknown'

def render(states):
    env = ImmutableSandboxedEnvironment(trim_blocks=False)
    env.filters['to_json'] = json.dumps
    env.globals.update(now=lambda: None, states=states, state_attr=lambda e,a: states[e].attributes.get(a) if e in states else None,
                       integration_entities=lambda domain: list(states) if domain == 'spooly' else [])
    return json.loads(env.from_string(SOURCE.read_text()).render())

def fixture():
    s = States()
    def put(e, state, **attrs):
        s[e] = State(str(state), attrs)
    put('sensor.livi_state', 'online', options=['online','offline'], printing=False, friendly_name='Livi State')
    put('sensor.harvey_state','online',options=['online','offline'],printing=False,friendly_name='Harvey State')
    put('sensor.angus_state','online',options=['online','offline'],printing=False,friendly_name='Angus State')
    put('sensor.h2s_state','unknown',options=['online','offline'],friendly_name='H2S State')
    put('sensor.little_man_state','unknown',options=['online','offline'],friendly_name='Little Man State')
    for n,title,weight,pct,color,mat,brand in [
        (1,'latte_brown',425.87,42.6,'#D3B7A7','PLA Matte','Bambu Lab'),
        (7,'iron_gray_metallic',599.26,59.9,'#43403D','PLA Metal','Bambu Lab'),
        (10,'iridium_gold_metallic',168.58,16.9,'#B39B84','PLA Metal','Bambu Lab'),
        (8,'gold',798.03,79.8,'#F4A925','PLA Silk+','Bambu Lab'),
        (16,'high_speed_black',934.96,93.5,'#000000','PLA','Sunlu'),
    ]:
        put(f'sensor.{n}_{title}_remaining_weight',weight,spool_size_grams=1000,manufacturer=brand,material=mat,color=color,color_name=title,fill_percent=pct)
        put(f'binary_sensor.{n}_{title}_low','on' if n == 10 else 'off',level='low')
    for name,groups in [('harvey',[(33,9)]),('angus',[(33,5)]),('h2s',[(1,4),(2,4)]),('livi',[(1,4),(2,4)]),('little_man',[(1,4)])]:
        for g,count in groups:
            for slot in range(1,count+1):
                put(f'sensor.{name}_{g}_{slot}','unknown',slot_id=f'{name}-{g}-{slot}')
    put('sensor.h2s_ext','unknown',slot_id='ext')
    for pos,n,title,mat,color in [(2,7,'Iron Gray Metallic','PLA Metal','#43403D'),(3,1,'Latte Brown','PLA Matte','#D3B7A7'),(4,10,'Iridium Gold Metallic','PLA Metal','#B39B84'),(6,8,'Gold','PLA Silk+','#F4A925')]:
        put(f'sensor.harvey_33_{pos}',title,slot_id=f'harvey-{pos}',spool_id=f'spool-{n}',number=n,material=mat,color=color)
    put('sensor.livi_2_3','High Speed Black',slot_id='livi-2-3',spool_id='spool-16',number=16,material='PLA',color='#000000')
    put('sensor.livi_ams_1_temperature',71.78,unit_of_measurement='°F')
    put('sensor.livi_ams_1_humidity',37,unit_of_measurement='%')
    return s

class SnapshotTests(unittest.TestCase):
    def printers(self,s=None):
        return {p['name']:p for p in render(fixture() if s is None else s)['printers']}
    def test_discovery_and_assignments(self):
        p=self.printers()
        self.assertEqual(set(p),{'Angus','Harvey','H2S','Little Man','Livi'})
        self.assertEqual(len(p['Harvey']['ams']),3)
        slots={s['label']:s for u in p['Harvey']['ams'] for s in u['slots']}
        self.assertEqual(slots['33-2']['remaining_grams'],599.26)
        self.assertEqual(slots['33-3']['remaining_grams'],425.87)
        self.assertEqual(slots['33-4']['remaining_percent'],16.9)
        self.assertEqual(slots['33-6']['manufacturer'],'Bambu Lab')
        self.assertTrue(slots['33-5']['empty'])
        self.assertEqual(p['Harvey']['alerts'][0]['title'],'Low filament: 33-4')
        livi=p['Livi']['ams'][1]['slots'][2]
        self.assertEqual(livi['remaining_grams'],934.96)
        self.assertEqual(livi['manufacturer'],'Sunlu')
        self.assertAlmostEqual(p['Livi']['ams'][0]['temperature'],22.1,places=1)
        self.assertEqual(p['Livi']['ams'][0]['humidity'],37)
        self.assertEqual(p['H2S']['ams'][-1]['kind'],'external')
        self.assertEqual(p['H2S']['state'],'unknown')
    def test_printing_and_active(self):
        s=fixture()
        s['sensor.livi_state'].attributes['printing']=True
        s['sensor.livi_progress']=State('42',{})
        s['sensor.livi_layer']=State('39',{})
        s['sensor.livi_time_remaining']=State('12',{})
        s['sensor.livi_active_spool']=State('High Speed Black',{'number':16,'spool_id':'spool-16'})
        livi=self.printers(s)['Livi']
        self.assertEqual(livi['job'],{'progress':42,'layer':39,'remaining_seconds':720})
        self.assertTrue(livi['ams'][1]['slots'][2]['active'])
    def test_unknown_and_unavailable(self):
        s=fixture()
        s['sensor.livi_2_3'].state='unavailable'
        livi=self.printers(s)['Livi']
        slot=livi['ams'][1]['slots'][2]
        self.assertFalse(slot['empty'])
        self.assertEqual(slot['material'],'Unavailable')
        self.assertIsNone(slot['remaining_grams'])
        self.assertIsNone(livi['job']['progress'])
    def test_empty(self):
        self.assertEqual(render(States())['printers'],[])
if __name__=='__main__':unittest.main(verbosity=2)
