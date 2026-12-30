"""Use only our compiled fixture and its own test log. Never launch the game."""
import json,re,subprocess,sys,shutil
from pathlib import Path
if not __debug__:raise RuntimeError('Enable assertions')
root=Path(__file__).resolve().parent
store=root.parent/'analysis'
store.mkdir(exist_ok=True)
log=root/'Chronicon-4K-Backup'/'Camera160-XV.log'
log.parent.mkdir(exist_ok=True)
scenes={
    'walk':(4,3600,40,42,130,5,110,0,5,1),
    'crowd':(2,1800,48,70,410,5,220,0,5,1),
    'tags':(4,1200,40,42,130,5,110,0,5,1,0,0,1),
    'crowd_tags':(2,1200,48,70,410,5,220,0,5,1,0,0,1),
    'fault':(4,300,40,35,100,5,80,1,5,1,1,1),
    'control':(4,300,40,0,0,5,0,0,5,0)
}
for scenario in sys.argv[1:] or scenes:
    cfg=scenes[scenario]
    print('Starting',scenario,cfg,flush=True)
    stamp=log.stat().st_mtime_ns if log.exists() else 0
    t=subprocess.run([str(root/'present_test.exe'),*map(str,cfg)],cwd=root,capture_output=True,timeout=210)
    status=t.stdout.decode(errors='replace')+t.stderr.decode(errors='replace')
    print(status,flush=True)
    (store/(scenario+'-run.txt')).write_text(status,encoding='utf-8')
    assert t.returncode==0 and log.exists() and log.stat().st_mtime_ns!=stamp
    shutil.copyfile(log,store/(scenario+'-trace.log'))
    rows=[dict((k,int(v)) for k,v in re.findall(r'(\w+)=(\d+)',s)) for s in log.read_text().splitlines()]
    if scenario in ('tags','crowd_tags'):
        # The fixture appends unrelated resize, VSync and multi-view
        # checks after the timed loop. Only keep whole stimulus windows.
        assert ('NPC scripts=%d, portal scripts=%d, speech scripts=%d,'%(cfg[1]*4,cfg[1]*2,cfg[1])) in status
        while rows and sum(r['frame_calls'] for r in rows)>cfg[1]:rows.pop()
        assert sum(r['frame_calls'] for r in rows)>cfg[1]*.8
    assert rows
    def total(k):return sum(a[k] for a in rows)
    data={k:total(k) for k in ['t_ms','frame_calls','xv_presents','skips','control_ok','control_bad','extra_pairs','moving_extra','extra_ok','extra_live','quick','steady','late','gap_gt_9375','late_probe','new_textures','queue_ok','direct_ok','queue_fail','no_slot','hero_only','watch','cached_inputs','live_inputs','staged','offscreen','carried','stage_fail','expired','past_due','gap_samples','prehero_gt6100']}
    data.update({k:total(k+'_ok') for k in ('player','enemy','pet','projectile','skill','fx','shadow','aura','lamp')})
    data.update({k:total(k) for k in ('tag_calls','tag_batches','tag_pans','tag_error','hud_error',
                                     'portal_draws','speech_draws')})
    data.update({k:max(v[k] for v in rows) for k in ('max_targets','max_vb','max_draws','gap_max_us','gap_p95_bound_us','gap_p99_bound_us','prehero_max_us')})
    stats=re.search(r'(\d+) steps, (\d+) Present calls, (\d+) motion passes, (\d+) skips.*?logic/s=([\d.]+) submitted/s=([\d.]+)',status)
    assert stats
    data.update(dict(zip(('logic_steps','present_attempts','motion_prepared','skipped','logic_per_s','submitted_per_s'),map(float,stats.groups()))))
    data['scenario']=list(cfg)
    data['presentation']='Hidden swap chain; wait for vblank when occluded. Not visible gameplay.'
    (store/(scenario+'.json')).write_text(json.dumps(data,indent=1),encoding='ascii')
    if scenario in ('tags','crowd_tags'):
        assert all(r['tag_calls']==r['frame_calls']*7 for r in rows)
        assert data['portal_draws']==2*data['speech_draws'] and data['speech_draws']>0
        assert data['tag_pans']>0 and data['tag_batches']>0
        assert data['tag_error']==data['hud_error']==0
    elif scenario in ('walk','crowd','control'):
        assert data['portal_draws']==data['speech_draws']==0
    if scenario in ('walk','crowd','tags','crowd_tags'):
        assert data['control_bad']==data['queue_fail']==data['no_slot']==0
        assert data['queue_ok']>cfg[1]*.85
        assert data['extra_ok']>=data['moving_extra']*.98 and data['extra_live']>=data['moving_extra']*.95
        assert data['submitted_per_s']>=157 and data['logic_per_s']>=59
        assert data['max_targets']>=8
        assert all(data[k]>0 for k in ('player','enemy','pet','projectile','skill','fx','shadow','aura','lamp'))
        assert all(r['new_textures']==0 for r in rows[1:] if r['t_ms']<=2200)
        assert data['stage_fail']==0 and abs(data['staged']-data['carried']-data['expired'])<=1
        assert data['gap_samples']==data['quick']+data['steady']+data['late']
        assert data['hero_only']==0
    if scenario=='fault':
        assert status.count('PASS real output positions')==2 and 'PASS 13 stale-frame guards' in status
        assert status.count('PASS portal and two speech rows')==2
    print('PASS',scenario,'aggregated completed windows',data,flush=True)
