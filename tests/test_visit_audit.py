import unittest
from research.visit_audit import transitions, summarize

class TestVisitAudit(unittest.TestCase):
    def test_parsing(self):
        s="MAP frame=180 group=0 number=9 matched=28\nworld-map-change:1:0 frame=222 type=1\nMAP frame=300 unverified=1"
        self.assertEqual(list(transitions(s)),[
            {"frame":180,"group":0,"number":9,"runner":"stock_scout"},
            {"frame":222,"group":1,"number":0,"runner":"hd_experimental"}
        ])
    def test_never_claims_hd_verification(self):
        catalog=[{"gruppo":str(i//50),"mappa":str(i%50),
            "nome":f"Test {i}","tipologia":"ROUTE"} for i in range(518)]
        r=summarize(catalog,"MAP frame=2 group=0 number=9 matched=28")
        self.assertEqual(r["observed"],1)
        self.assertFalse(r["rows"][9]["hd_pixel_parity_verified"])
        self.assertFalse(r["rows"][9]["hms_verified"])
        self.assertEqual(r["rows"][10]["status"],"NOT_VISITED")
if __name__=="__main__":unittest.main()
